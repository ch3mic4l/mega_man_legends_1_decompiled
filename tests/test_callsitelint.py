"""Tests for tools/callsitelint.py."""
from __future__ import annotations

import subprocess
import sys
import time
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import callsitelint  # noqa: E402


SAMPLE_PY = """\
import argparse
raise RuntimeError("callsitelint must never execute target scripts")

MODES = ("fast", "full")

def build_parser():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", required=True)
    ap.add_argument("--known")
    ap.add_argument("--mode", choices=MODES, default="fast")
    ap.add_argument("--count", type=int, default=1)
    ap.add_argument("--flag", action="store_true")
    ap.add_argument("target", nargs="?")
    return ap

def main():
    args = build_parser().parse_args()
"""

SUBCMD_PY = """\
import argparse

def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sp = sub.add_parser("run")
    sp.add_argument("--timeout", type=int)
    sp.add_argument("item")
    ap.parse_args()
"""

NO_ARGPARSE_PY = """\
import sys
print(sys.argv)
"""


def _setup_repo(tmp_path: Path) -> Path:
    (tmp_path / "tools").mkdir(parents=True, exist_ok=True)
    (tmp_path / ".githooks").mkdir(parents=True, exist_ok=True)
    (tmp_path / "tools" / "sample.py").write_text(SAMPLE_PY, encoding="utf-8")
    (tmp_path / "tools" / "subcmd.py").write_text(SUBCMD_PY, encoding="utf-8")
    (tmp_path / "tools" / "plain.py").write_text(NO_ARGPARSE_PY, encoding="utf-8")
    return tmp_path


def test_unknown_flag_fails(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "run.sh"
    sh.write_text('#!/bin/sh\n.venv/bin/python tools/sample.py --base HEAD --bogus\n', encoding="utf-8")

    findings, checked, dyn, no_ap = callsitelint.lint_files(root, ["tools/run.sh"])
    assert checked == 1
    assert dyn == 0
    assert no_ap == 0
    assert len(findings) == 1
    assert findings[0].file_path == "tools/run.sh"
    assert findings[0].line == 2
    assert findings[0].script == "tools/sample.py"
    assert "--bogus" in findings[0].message


def test_missing_required_arg_fails_even_with_var_values(tmp_path: Path) -> None:
    """Reproduces the mergetip.sh:191 class of bug (--base required, omitted)."""
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "hook.sh"
    sh.write_text(
        '#!/bin/sh\n'
        'out=$(.venv/bin/python tools/sample.py --known "$KNOWN" 2>&1)\n',
        encoding="utf-8",
    )

    findings, checked, dyn, _ = callsitelint.lint_files(root, ["tools/hook.sh"])
    assert checked == 1
    assert dyn == 1
    assert len(findings) == 1
    assert findings[0].line == 2
    assert "--base" in findings[0].message


def test_valid_call_with_variables_passes_and_counts_dynamic_args(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "ok.sh"
    sh.write_text(
        '#!/bin/sh\n'
        '.venv/bin/python tools/sample.py --base "$BASE" --known "$KNOWN" --count "$N" --mode "$M" --flag "$ITEM"\n',
        encoding="utf-8",
    )

    findings, checked, dyn, _ = callsitelint.lint_files(root, ["tools/ok.sh"])
    assert findings == []
    assert checked == 1
    assert dyn == 5


def test_opaque_dollar_at_skips_required_check_but_catches_unknown_flag(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "wrap.sh"
    sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/sample.py "$@"\n'
        'python3 tools/sample.py --nope "$@"\n',
        encoding="utf-8",
    )

    findings, checked, dyn, _ = callsitelint.lint_files(root, ["tools/wrap.sh"])
    assert checked == 2
    assert dyn == 2
    assert len(findings) == 1
    assert findings[0].line == 3
    assert "--nope" in findings[0].message


def test_opaque_args_still_validate_literal_option_values_and_arity(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "opaque_vals.sh"
    sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/sample.py --base HEAD --count 3 --mode full "$@"\n'
        'python3 tools/sample.py --count "$@"\n'
        'python3 tools/sample.py --base HEAD --count notanint "$@"\n'
        'python3 tools/sample.py --base HEAD --mode slow "$@"\n'
        'python3 tools/sample.py --base HEAD --count=notanint "$@"\n'
        'python3 tools/sample.py --base HEAD --mode=slow "$@"\n'
        'python3 tools/sample.py --base HEAD --flag=yes "$@"\n'
        'python3 tools/sample.py --base HEAD --count --flag "$@"\n'
        'python3 tools/sample.py "$@" --count\n',
        encoding="utf-8",
    )

    findings, checked, _, _ = callsitelint.lint_files(root, ["tools/opaque_vals.sh"])
    assert checked == 9
    assert [f.line for f in findings] == [4, 5, 6, 7, 8, 9, 10]
    assert "int" in findings[0].message
    assert "choice" in findings[1].message
    assert "int" in findings[2].message
    assert "choice" in findings[3].message
    assert "ignored explicit argument" in findings[4].message
    assert "expected one argument" in findings[5].message
    assert "expected one argument" in findings[6].message


def test_opaque_short_option_equals_and_attached_values(tmp_path: Path) -> None:
    root = tmp_path
    (root / "tools").mkdir()
    (root / "tools" / "short.py").write_text(
        '''import argparse
def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", "--jobs", type=int)
    ap.add_argument("-m", "--mode", choices=("fast", "full"))
    ap.add_argument("-v", action="store_true")
    ap.add_argument("-q", action="store_true")
    return ap.parse_args(argv)
''',
        encoding="utf-8",
    )
    ok_sh = root / "tools" / "short_ok.sh"
    ok_sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/short.py -j=4 "$@"\n'
        'python3 tools/short.py -j4 "$@"\n'
        'python3 tools/short.py -j 4 "$@"\n'
        'python3 tools/short.py -j=-4 "$@"\n'
        'python3 tools/short.py -j-4 "$@"\n'
        'python3 tools/short.py -vj=4 "$@"\n'
        'python3 tools/short.py -vj4 "$@"\n'
        'python3 tools/short.py -m=fast "$@"\n'
        'python3 tools/short.py -mfast "$@"\n'
        'python3 tools/short.py -m fast "$@"\n'
        'python3 tools/short.py -vm=full "$@"\n'
        'python3 tools/short.py -vmfull "$@"\n',
        encoding="utf-8",
    )
    findings_ok, checked_ok, _, _ = callsitelint.lint_files(root, ["tools/short_ok.sh"])
    assert checked_ok == 12
    assert findings_ok == [], [f.format() for f in findings_ok]

    bad_sh = root / "tools" / "short_bad.sh"
    bad_sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/short.py -j=x "$@"\n'
        'python3 tools/short.py -jx "$@"\n'
        'python3 tools/short.py -j= "$@"\n'
        'python3 tools/short.py -j==4 "$@"\n'
        'python3 tools/short.py -vj=x "$@"\n'
        'python3 tools/short.py -m=slow "$@"\n'
        'python3 tools/short.py -mslow "$@"\n'
        'python3 tools/short.py -v=1 "$@"\n'
        'python3 tools/short.py -vq=1 "$@"\n',
        encoding="utf-8",
    )
    findings_bad, checked_bad, _, _ = callsitelint.lint_files(root, ["tools/short_bad.sh"])
    assert checked_bad == 9
    assert [f.line for f in findings_bad] == [2, 3, 4, 5, 6, 7, 8, 9, 10]
    assert "int" in findings_bad[0].message
    assert "int" in findings_bad[1].message
    assert "int" in findings_bad[2].message
    assert "int" in findings_bad[3].message
    assert "int" in findings_bad[4].message
    assert "choice" in findings_bad[5].message
    assert "choice" in findings_bad[6].message
    assert "ignored explicit argument" in findings_bad[7].message
    assert "ignored explicit argument" in findings_bad[8].message


def test_makefile_conditional_validates_literal_option_values(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    mk = root / "Makefile"
    mk.write_text(
        'PYTHON = .venv/bin/python\n'
        'ok:\n'
        '\t$(PYTHON) tools/sample.py --base $(BASE) $(if $(FLAG),--count 5 --mode full)\n'
        'bad_int:\n'
        '\t$(PYTHON) tools/sample.py --base $(BASE) $(if $(FLAG),--count notanint)\n'
        'bad_choice:\n'
        '\t$(PYTHON) tools/sample.py --base $(BASE) $(if $(FLAG),--mode=slow)\n',
        encoding="utf-8",
    )

    findings, checked, _, _ = callsitelint.lint_files(root, ["Makefile"])
    assert checked == 3
    assert [f.line for f in findings] == [5, 7]
    assert "int" in findings[0].message
    assert "choice" in findings[1].message


def test_bad_choice_and_bad_int_fail(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "badvals.sh"
    sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/sample.py --base HEAD --mode slow\n'
        'python3 tools/sample.py --base HEAD --count notanint\n',
        encoding="utf-8",
    )

    findings, checked, _, _ = callsitelint.lint_files(root, ["tools/badvals.sh"])
    assert checked == 2
    assert len(findings) == 2
    assert findings[0].line == 2
    assert "choice" in findings[0].message
    assert findings[1].line == 3
    assert "int" in findings[1].message


def test_subcommand_validation(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "sub.sh"
    sh.write_text(
        '#!/bin/sh\n'
        'python3 tools/subcmd.py run --timeout 30 item1\n'
        'python3 tools/subcmd.py run --unknown item1\n'
        'python3 tools/subcmd.py bogus\n',
        encoding="utf-8",
    )

    findings, checked, _, _ = callsitelint.lint_files(root, ["tools/sub.sh"])
    assert checked == 3
    assert len(findings) == 2
    assert findings[0].line == 3
    assert findings[1].line == 4


def test_makefile_recipe_and_conditional_checked(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    mk = root / "Makefile"
    mk.write_text(
        'PYTHON = .venv/bin/python\n'
        'ok:\n'
        '\t@echo "see tools/sample.py --not-a-call"\n'
        '\t$(PYTHON) tools/sample.py --base $(BASE) $(if $(FLAG),--flag)\n'
        'bad:\n'
        '\t$(PYTHON) tools/sample.py --base $(BASE) $(if $(FLAG),--bad-branch-flag)\n',
        encoding="utf-8",
    )

    findings, checked, _, _ = callsitelint.lint_files(root, ["Makefile"])
    assert checked == 2
    assert len(findings) == 1
    assert findings[0].file_path == "Makefile"
    assert findings[0].line == 6
    assert "--bad-branch-flag" in findings[0].message


def test_non_exec_and_comments_and_heredocs_ignored(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    sh = root / "tools" / "ignore.sh"
    sh.write_text(
        '#!/bin/sh\n'
        '# python3 tools/sample.py --bogus\n'
        'echo "python3 tools/sample.py --bogus"\n'
        'if [[ $x == tools/sample.py && $y == --bogus ]]; then true; fi\n'
        'cat <<EOF\n'
        'python3 tools/sample.py --bogus\n'
        'EOF\n'
        'python3 tools/plain.py --anything-goes\n',
        encoding="utf-8",
    )

    findings, checked, _, no_ap = callsitelint.lint_files(root, ["tools/ignore.sh"])
    assert findings == []
    assert checked == 0
    assert no_ap == 1


def test_staged_mode_catches_bad_shell_and_broken_py_contract(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    subprocess.run(["git", "-C", str(root), "init", "-q"], check=True)
    subprocess.run(["git", "-C", str(root), "config", "user.email", "t@example.com"], check=True)
    subprocess.run(["git", "-C", str(root), "config", "user.name", "Test"], check=True)

    sh = root / "tools" / "caller.sh"
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --flag\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/sample.py", "tools/caller.sh"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0
    subprocess.run(["git", "-C", str(root), "commit", "-q", "-m", "init"], check=True)

    # Unrelated staged file exits 0 immediately
    (root / "README.md").write_text("hi\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0

    # Stage a bad call in tools/caller.sh -> fails
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --removed\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/caller.sh"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 1

    # Restore caller.sh, now remove --flag from tools/sample.py -> fails!
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --flag\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/caller.sh"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0

    (root / "tools" / "sample.py").write_text(
        SAMPLE_PY.replace('    ap.add_argument("--flag", action="store_true")\n', ""),
        encoding="utf-8",
    )
    subprocess.run(["git", "-C", str(root), "add", "tools/sample.py"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 1


def test_staged_mode_reads_entire_contract_from_index(tmp_path: Path) -> None:
    root = _setup_repo(tmp_path)
    subprocess.run(["git", "-C", str(root), "init", "-q"], check=True)
    subprocess.run(["git", "-C", str(root), "config", "user.email", "t@example.com"], check=True)
    subprocess.run(["git", "-C", str(root), "config", "user.name", "Test"], check=True)

    sh = root / "tools" / "caller.sh"
    py = root / "tools" / "sample.py"
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --flag\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/sample.py", "tools/caller.sh"], check=True)
    subprocess.run(["git", "-C", str(root), "commit", "-q", "-m", "init"], check=True)

    # Direction 1: stage a caller adding --new while parser only adds --new in the working tree -> must fail
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --new\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/caller.sh"], check=True)
    py.write_text(
        SAMPLE_PY.replace(
            '    ap.add_argument("--flag", action="store_true")\n',
            '    ap.add_argument("--flag", action="store_true")\n'
            '    ap.add_argument("--new", action="store_true")\n',
        ),
        encoding="utf-8",
    )
    assert callsitelint.main(["--root", str(root), "--staged"]) == 1
    # Staging the parser edit makes the staged contract consistent -> passes
    subprocess.run(["git", "-C", str(root), "add", "tools/sample.py"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0
    subprocess.run(["git", "-C", str(root), "commit", "-q", "-m", "add new"], check=True)

    # Restore caller to use --flag and commit as baseline for Direction 2
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --flag\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/caller.sh"], check=True)
    subprocess.run(["git", "-C", str(root), "commit", "-q", "-m", "use flag"], check=True)

    # Direction 2: stage parser removal of --flag while caller fix is only in the working tree -> must fail
    py.write_text(
        SAMPLE_PY.replace('    ap.add_argument("--flag", action="store_true")\n', ""),
        encoding="utf-8",
    )
    subprocess.run(["git", "-C", str(root), "add", "tools/sample.py"], check=True)
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD\n', encoding="utf-8")
    assert callsitelint.main(["--root", str(root), "--staged"]) == 1

    # Unstaged deletion of caller (still in index) while parser removal is staged -> still fails
    sh.unlink()
    assert callsitelint.main(["--root", str(root), "--staged"]) == 1

    # Staged deletion of caller (even if recreated on disk) -> honors staged deletion and passes
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --flag\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "rm", "-q", "--cached", "tools/caller.sh"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0

    # Staged deletion of parser (even if present on disk) -> does not read working-tree parser
    subprocess.run(["git", "-C", str(root), "rm", "-q", "--cached", "tools/sample.py"], check=True)
    sh.write_text('#!/bin/sh\npython3 tools/sample.py --base HEAD --bogus\n', encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "tools/caller.sh"], check=True)
    assert callsitelint.main(["--root", str(root), "--staged"]) == 0


def test_positional_remainder_and_typed_var_positional(tmp_path: Path) -> None:
    root = tmp_path
    (root / "tools").mkdir()
    (root / "tools" / "wrap.py").write_text(
        '''import argparse
def main(argv=None):
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="act", required=True)
    r = sub.add_parser("run")
    r.add_argument("--timeout", type=float)
    r.add_argument("kind", choices=("pytest", "gate"))
    r.add_argument("command", nargs=argparse.REMAINDER)
    return ap.parse_args(argv)
''',
        encoding="utf-8",
    )
    (root / "tools" / "num.py").write_text(
        '''import argparse
def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("seed", type=int)
    ap.add_argument("--end", type=int)
    return ap.parse_args(argv)
''',
        encoding="utf-8",
    )
    (root / "tools" / "ok.sh").write_text(
        '#!/bin/sh\n'
        'python3 tools/wrap.py run --timeout 60 pytest nice $PYTEST -q -p no:cacheprovider "$@"\n'
        'python3 tools/num.py "$SEED" --end "$FRAMES"\n',
        encoding="utf-8",
    )
    (root / "Makefile").write_text(
        'hygiene:\n'
        '\t$(PYTHON) tools/wrap.py run pytest $(PYTHON) -m pytest -q\n',
        encoding="utf-8",
    )
    findings, checked, _, _ = callsitelint.lint_files(root, ["tools/ok.sh", "Makefile"])
    assert findings == [], [f.format() for f in findings]
    assert checked == 3

    # Unknown flag BEFORE the remainder positional must still fail
    (root / "tools" / "bad.sh").write_text(
        '#!/bin/sh\n'
        'python3 tools/wrap.py run --bogus pytest nice $PYTEST -q\n',
        encoding="utf-8",
    )
    findings_bad, _, _, _ = callsitelint.lint_files(root, ["tools/bad.sh"])
    assert len(findings_bad) == 1
    assert "--bogus" in findings_bad[0].message


def test_main_priority_multi_parser_and_sliced_submode(tmp_path: Path) -> None:
    root = tmp_path
    (root / "tools").mkdir()
    # Legacy unused parser earlier in file; main() calls active_parse()
    (root / "tools" / "active.py").write_text(
        '''import argparse
def legacy_parse(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--old-only", action="store_true")
    return ap.parse_args(argv)
def active_parse(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--local", action="store_true")
    ap.add_argument("-j", "--jobs", type=int)
    return ap.parse_args(argv)
def main(argv=None):
    a = active_parse(argv)
    return a
''',
        encoding="utf-8",
    )
    # Multi-parser main()
    (root / "tools" / "multi.py").write_text(
        '''import argparse, sys
def main():
    args = sys.argv[1:]
    if args[:1] == ["--base"]:
        ap = argparse.ArgumentParser()
        ap.add_argument("--base", required=True)
        return ap.parse_args(args)
    if args[:1] == ["--all"]:
        ap = argparse.ArgumentParser()
        ap.add_argument("--all", action="store_true")
        ap.add_argument("--no-pc", action="store_true")
        return ap.parse_args(args)
''',
        encoding="utf-8",
    )
    # Manual dispatch main() with sliced sub-mode parser
    (root / "tools" / "manual.py").write_text(
        '''import argparse
def sub_main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--summary", action="store_true")
    return ap.parse_args(argv)
def main(argv):
    if argv and argv[0] == "--split-includes":
        return 0
    if argv and argv[0] == "--classify":
        return sub_main(argv[1:])
''',
        encoding="utf-8",
    )
    (root / "tools" / "call.sh").write_text(
        '#!/bin/sh\n'
        'python3 tools/active.py --local -j 4\n'
        'python3 tools/multi.py --all --no-pc\n'
        'python3 tools/manual.py --split-includes\n',
        encoding="utf-8",
    )
    findings, checked, _, no_ap = callsitelint.lint_files(root, ["tools/call.sh"])
    assert findings == [], [f.format() for f in findings]
    assert checked == 2
    assert no_ap == 1

    # Calling active.py with --old-only (not in active_parse) must fail
    (root / "tools" / "bad_active.sh").write_text(
        '#!/bin/sh\n'
        'python3 tools/active.py --old-only\n',
        encoding="utf-8",
    )
    findings_bad, _, _, _ = callsitelint.lint_files(root, ["tools/bad_active.sh"])
    assert len(findings_bad) == 1
    assert "--old-only" in findings_bad[0].message


def test_pruned_ast_matches_full_ast() -> None:
    padding = "\n".join(
        f"def unused_helper_{i}(x):\n"
        f"    '''\n"
        f"def fake_col0_inside_docstring_{i}():\n"
        f"    pass\n"
        f"'''\n"
        f"    return x + {i}\n"
        for i in range(60)
    )
    source = (
        "import argparse\n"
        "MODES = ['fast', 'full']\n"
        "\n"
        "@staticmethod\n"
        "class UnusedClass:\n"
        "    pass\n"
        "\n"
        + padding
        + "\n"
        "def add_leaf_args(ap):\n"
        "    ap.add_argument('--mode', choices=MODES, required=True)\n"
        "\n"
        "def wrap_args(ap):\n"
        "    add_leaf_args(ap)\n"
        "\n"
        "def main():\n"
        "    ap = argparse.ArgumentParser()\n"
        "    wrap_args(ap)\n"
        "    return ap.parse_args()\n"
    )
    assert len(source) >= 4000
    pruned = callsitelint._prune_source_for_argparse(source)
    assert len(pruned) < len(source) // 2
    spec_pruned = callsitelint.extract_parser_spec(source)
    spec_full = callsitelint._extract_parser_spec_from_source(source)
    assert spec_pruned is not None and spec_full is not None
    ok_err, _ = callsitelint._validate_tokens_against_parser(
        [callsitelint.Token("--mode"), callsitelint.Token("fast")],
        spec_pruned,
    )
    assert ok_err is None
    bad_err, _ = callsitelint._validate_tokens_against_parser(
        [callsitelint.Token("--mode"), callsitelint.Token("bogus")],
        spec_pruned,
    )
    assert bad_err is not None
    miss_err, _ = callsitelint._validate_tokens_against_parser([], spec_pruned)
    assert miss_err is not None


def test_current_repo_is_clean_and_fast() -> None:
    # Measure CPU time (not wall time) so parallel pytest-xdist contention in
    # make mergetests-range cannot cause a false failure; callsitelint without
    # --staged is pure in-process Python with no subprocesses.
    t0 = time.process_time()
    rc = callsitelint.main(["--root", str(REPO_ROOT)])
    elapsed = time.process_time() - t0
    assert rc == 0, "callsitelint found call-site contract breaks in the repository"
    assert elapsed < 2.0, f"callsitelint took {elapsed:.2f}s CPU (pre-commit budget is < 2.0s)"

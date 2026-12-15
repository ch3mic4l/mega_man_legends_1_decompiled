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


def test_current_repo_is_clean_and_fast() -> None:
    t0 = time.monotonic()
    rc = callsitelint.main(["--root", str(REPO_ROOT)])
    elapsed = time.monotonic() - t0
    assert rc == 0, "callsitelint found call-site contract breaks in the repository"
    assert elapsed < 2.0, f"callsitelint took {elapsed:.2f}s (pre-commit budget is < 2.0s)"

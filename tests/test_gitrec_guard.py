"""No new hand-written tab split of git output in tools/ or tests/ (m7-toolfix20a; retro 2026-12-21 Tier A #2).

git's records are decoded by tools/gitrec.py alone. Any other `split` / `rsplit` / `partition` / `rpartition` at a tab must be in
ALLOWED, which names the text it splits. A new entry is for text git did not write."""
import ast
import re
from collections import Counter
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SPLITS = ("split", "rsplit", "partition", "rpartition")
TAB = ("\t", b"\t")
MAYBE = re.compile(r"\br?(?:split|partition)\b")
TABBED = re.compile(r"\\t|\\x09|\\u0009|\\011|\t")

# (file, function): (tab splits in it, the text they split)
ALLOWED = {
    ("tools/check_hygiene.py", "tree_entries"): (1, "git ls-tree -z; the hook is copied and run as one file, so it cannot import "
                                                    "gitrec, and a record without a tab raises there"),
    ("tools/mjs/gate.py", "farm_tests"): (1, "config/gate_pytest.tsv"),
    ("tools/orch/gate_pytest_farm.py", "allowed_files"): (1, "config/gate_pytest.tsv"),
    ("tools/orch/gate_pytest_farm.py", "load_times"): (1, "a table of test times"),
    ("tools/orch/mergetests.py", "load_times"): (1, "a table of test times"),
    ("tools/pc/callmap.py", "parse_nm"): (1, "nm output"),
    ("tools/pc/callmap.py", "read_leg"): (2, "a call-map leg table"),
    ("tools/pc/callmap.py", "read_table"): (2, "a call-map table"),
    ("tools/pc/flicker_report.py", "read_log"): (1, "a pc_game --flicker-log file"),
    ("tools/pc/pc_farm_build.py", "read_receipt"): (1, "a build receipt"),
    ("tools/pc/optionpairs.py", "listed"): (1, "pc_game --list-options output"),
    ("tools/pc/vk_fbcensus.py", "read_leg"): (2, "a framebuffer-census leg table (written by src/pc/gpu/fbcensus.c)"),
    ("tools/pc/vk_fbcensus.py", "read_table"): (2, "a merged framebuffer-census table"),
    ("tools/servbot_status.py", "runner_line"): (1, "tools/runner_hosts.py output"),
    ("tools/trace_report.py", "parse_log"): (1, "a trace log"),
    ("tests/test_autodecomp_farm.py", "test_main_writes_the_table_and_the_nearmisses"): (3, "autodecomp's tables"),
    ("tests/test_callmap.py", "test_hook_stack_released_with_its_coroutine"): (1, "a call-map table"),
    ("tests/test_devicelint.py", "test_classify_cli_filters_keep_the_whole_tree_evidence"): (2, "devicelint's --tsv output"),
    ("tests/test_devicelint.py", "test_classify_cli_rows_and_tsv"): (1, "devicelint's --tsv output"),
    ("tests/test_fnlcensus.py", "test_cli_why_and_tasks_file"): (1, "fnlcensus's tasks file"),
    ("tests/test_gate_pytest_farm.py", "test_no_farm_file_passes_silently_without_a_build_or_game_input"): (1, "config/gate_pytest.tsv"),
    ("tests/test_option_table.py", "listed"): (1, "pc_game --list-options output"),
    ("tests/test_option_table.py", "test_what_a_player_reads"): (1, "tests/pc_option_table.c output"),
    ("tests/test_routesearch.py", "test_sweep_ranks_prunes_and_writes_the_table"): (2, "routesearch's table"),
    ("tests/test_routesearch.py", "test_sweep_reports_a_crash_a_timeout_and_a_bad_expression"): (1, "routesearch's table"),
}


def tab_splits(source):
    """Counter {innermost function name (or <module>): tab splits} of Python SOURCE; the separator a literal or a name bound to one."""
    if not (MAYBE.search(source) and TABBED.search(source)):
        return Counter()
    tree = ast.parse(source)
    is_tab = lambda n: isinstance(n, ast.Constant) and n.value in TAB
    names = {t.id for n in ast.walk(tree) if isinstance(n, ast.Assign) and is_tab(n.value) for t in n.targets if isinstance(t, ast.Name)}
    found = Counter()

    def walk(node, where):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            where = node.name
        if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) and node.func.attr in SPLITS:
            args = [*node.args, *(k.value for k in node.keywords)]
            found[where] += any(is_tab(a) or isinstance(a, ast.Name) and a.id in names for a in args)
        for child in ast.iter_child_nodes(node):
            walk(child, where)
    walk(tree, "<module>")
    return +found


def scan(root):
    """{(file, function): count} over ROOT's tools/ and tests/, without the submodules and tools/gitrec.py."""
    subs = re.findall(r"^\s*path = (\S+)$", (root / ".gitmodules").read_text(encoding="utf-8"), re.M)
    out = {}
    for folder in ("tools", "tests"):
        files = sorted((root / folder).rglob("*.py"))
        assert files, f"no Python file under {root / folder}"
        for path in files:
            rel = path.relative_to(root).as_posix()
            if rel == "tools/gitrec.py" or any(rel.startswith(s + "/") for s in subs):
                continue
            for where, count in tab_splits(path.read_text(encoding="utf-8")).items():
                out[rel, where] = count
    return out


def findings(found, allowed):
    bad = [f"{f}: {fn}: {n} split(s) at a tab, {allowed.get((f, fn), (0,))[0]} allowed: decode git output with tools/gitrec.py; for "
           "other text add the row to ALLOWED with its source" for (f, fn), n in sorted(found.items()) if n > allowed.get((f, fn), (0,))[0]]
    return bad + [f"{f}: {fn}: ALLOWED says {n}, found {found.get((f, fn), 0)}: lower or drop the row"
                  for (f, fn), (n, _why) in sorted(allowed.items()) if found.get((f, fn), 0) < n]


def test_no_tab_split_outside_gitrec():
    assert findings(scan(ROOT), ALLOWED) == []


@pytest.mark.parametrize("line", [
    'x.split("\\t")', "x.split('\\t', 1)", 'x.split(sep="\\t")', 'x.split(b"\\t")', 'x.rsplit("\\t")', 'x.partition("\\t")',
    'x.rpartition(b"\\t")', 'x.split("\\x09")', 'x.split("\t")', '[l.split("\\t")[1] for l in x]'])
def test_each_split_form_is_found(line):
    assert tab_splits(f"def f(x):\n    return {line}\n") == {"f": 1}


def test_a_named_tab_is_found():
    assert tab_splits('SEP = "\\t"\ndef f(x):\n    return x.split(SEP)\n') == {"f": 1}


@pytest.mark.parametrize("line", ['x.split()', 'x.split("\\0")', 'x.split(",") + ["\\t"]', '"\\t".join(x.split())', 'x.replace("\\t", " ")'])
def test_other_text_work_is_not_found(line):
    assert tab_splits(f"def f(x):\n    return {line}\n") == {}


def test_a_new_split_is_refused_and_a_stale_row_too(tmp_path):
    (tmp_path / ".gitmodules").write_text('[submodule "s"]\n\tpath = tools/sub\n')
    for rel, text in {"tools/a.py": 'def f(out):\n    return [r.split("\\t") for r in out]\n', "tests/test_a.py": "pass\n",
                      "tools/sub/b.py": 'x = "".split("\\t")\n', "tools/gitrec.py": 'x = "".split("\\t")\n'}.items():
        (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / rel).write_text(text)
    found = scan(tmp_path)
    assert found == {("tools/a.py", "f"): 1}
    assert len(findings(found, {})) == 1 and "tools/gitrec.py" in findings(found, {})[0]
    assert findings(found, {("tools/a.py", "f"): (1, "x")}) == []
    assert "lower or drop" in findings(found, {("tools/a.py", "f"): (2, "x")})[0]


def test_an_unparsable_file_fails_the_scan():
    with pytest.raises(SyntaxError):
        tab_splits('def f(:\n    x.split("\\t")\n')


def test_a_missing_folder_fails_the_scan(tmp_path):
    (tmp_path / ".gitmodules").write_text("")
    with pytest.raises(AssertionError, match="no Python file"):
        scan(tmp_path)

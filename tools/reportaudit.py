"""Commit and candidate evidence checks used by reportlint (retro 2026-11-30 #2/#3).

All repository evidence is read at the reported revisions; never check out or
modify a lane. Findings use reportlint's (rule, report line, message) protocol.
"""
import re
import subprocess

import checksummary

SHA = re.compile(r"(?<![\w])[0-9a-f]{7,40}(?![\w])")
RESULT = re.compile(r"\b(?:exit\s*[:=]?\s*0|rc\s*=\s*0|byte[- ]identical|\d+\s+findings?|clean|PASS|OK)\b", re.I)
NEGATIVE = re.compile(r"\b(?:never|not run|skipped|unchecked|missing|not checked|checked together|combined tree)\b", re.I)
CHECK_INPUTS = ("src/", "include/", "config/")
BUILD_INPUTS = {"Makefile", "configure.py", "tools/mergedeps.py"}


def git(tree, *args):
    run = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True, timeout=90)
    if run.returncode:
        raise ValueError(f"git {' '.join(args[:3])}: {run.stderr.strip()[:160]}")
    return run.stdout


def commits(tree, base, tip):
    return [tuple(x.split("\0", 1)) for x in git(
        tree, "log", "--first-parent", "--no-merges", "--format=%H%x00%s", f"{base}..{tip}").splitlines()]


def covered(path):
    return (path.startswith(CHECK_INPUTS) or path in BUILD_INPUTS
            or path.startswith(("tools/maspsx-patches/", "tools/asm/", "tools/disc/")))


def evidence_revisions(tree, lines, command):
    """An explicit command/result/SHA on one line; a commit-list entry is no run.

    Negative or combined-tree statements cannot establish individual trees.
    Fenced examples are removed by the caller, as are reportlint diagnostics.
    """
    found = set()
    for line in lines:
        if command not in line or not RESULT.search(line) or NEGATIVE.search(line):
            continue
        for token in SHA.findall(line):
            rev = checksummary.resolve(tree, token)
            if rev:
                found.add(rev)
    return found


def per_commit(tree, base, tip, lines, brief, runs=()):
    """[H1] Require each covered commit's own tree, not a later combined tree."""
    text = "\n".join(lines)
    asks = re.compile(r"(?:make check`?[^\n.]{0,90}(?:per[- ]commit|each commit)|"
                      r"(?:per[- ]commit|each commit)[^\n.]{0,90}make check)", re.I)
    if not asks.search((brief or "") + "\n" + text):
        return []
    checked = evidence_revisions(tree, lines, "make check")
    for run in runs:
        if (run.get("check") == "make check" and run.get("exit") == 0
                and str(run.get("dirty")) == "0" and run.get("rev")):
            checked.add(run["rev"])
    out = []
    for rev, _ in commits(tree, base, tip):
        paths = git(tree, "diff-tree", "--no-commit-id", "--name-only", "-r", rev).splitlines()
        if any(covered(p) for p in paths) and rev not in checked:
            out.append(("H1", 1, f"commit {rev} changes make-check inputs but has no `make check` result at its own SHA; "
                        "validate that exact tree and cite its SHA and exit-0/byte-identical result; a later combined tree does not count"))
    return out


def pre_rename(tree, base, tip, lines, brief):
    """[H2] A required pre-rename check must name an ancestor of each [sym]."""
    match = re.search(r"(?:check before you rename|pre[- ]rename checks?).*?(?=\n\s*\n|\n- \*\*|\Z)", brief or "", re.I | re.S)
    if not match:
        return []
    block = match[0]
    commands = [name for name in ("fakematch", "namepreflight") if name in block
                and not re.search(rf"{name}[^)]*where it fits", block)]
    out = []
    for command in commands:
        refs = evidence_revisions(tree, lines, command)
        for rev, subject in commits(tree, base, tip):
            if not subject.startswith("[sym]"):
                continue
            if any(ref != rev and subprocess.run(["git", "merge-base", "--is-ancestor", ref, rev],
                                                  cwd=tree, capture_output=True).returncode == 0 for ref in refs):
                continue
            out.append(("H2", 1, f"rename commit {rev} lacks pre-rename `{command}` command/result at a strict ancestor; "
                        "cite its parent (or earlier ancestor) and actual result, not a final range run or substitute assessment"))
    return out

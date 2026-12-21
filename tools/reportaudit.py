"""Commit and candidate evidence checks used by reportlint (retro 2026-11-30 #2/#3).

All repository evidence is read at the reported revisions; never check out or
modify a lane. Findings use reportlint's (rule, report line, message) protocol.
"""
import os
import re
import subprocess
import posixpath
from pathlib import PurePosixPath

import checksummary
from rangebase import comparison_base
import retrypool

SHA = re.compile(r"(?<![\w])[0-9a-f]{7,40}(?![\w])")
RESULT = re.compile(r"\b(?:exit\s*[:=]?\s*0|rc\s*=\s*0|byte[- ]identical|\d+\s+findings?|clean|PASS|OK)\b", re.I)
NEGATIVE = re.compile(r"\b(?:never|not run|skipped|unchecked|missing|not checked|checked together|combined tree)\b", re.I)
CHECK_INPUTS = ("src/", "include/", "config/")
BUILD_INPUTS = {
    "Makefile", "configure.py", "tools/mergedeps.py", "tools/split_asm.py",
    "tools/psxexe.py", "tools/extern_absolute.py", "tools/ovl_symbols.py",
    "tools/build_arc.py", "tools/mmlarc.py", "tools/extract_ovl.py",
    "tools/ld_rebase.py", "tools/shift.py", "tools/absrefs.py", "tools/gprobe.py",
    "tools/expected.py", "tools/maspsx", "tools/splat",
}


def git(tree, *args):
    run = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True, timeout=90)
    if run.returncode:
        raise ValueError(f"git {' '.join(args[:3])}: {run.stderr.strip()[:160]}")
    return run.stdout


def commits(tree, base, tip):
    return [tuple(x.split("\0", 1)) for x in git(
        tree, "log", "--first-parent", "--no-merges", "--format=%H%x00%s", f"{base}..{tip}").splitlines()]


def legacy_bounds(tree, text, tip):
    """Older reports spell BASE separately; Tested fixes the tip. Never guess.

    Used only by these evidence checks, not to excuse an invalid Review range.
    """
    tokens = re.findall(r"(?im)^BASE\s*(?:=\s*)?`?([0-9a-f]{7,40})\b", text)
    bases = {checksummary.resolve(tree, token) for token in tokens}
    bases.discard(None)
    if len(bases) != 1 or not tip:
        return None
    base = bases.pop()
    if subprocess.run(["git", "merge-base", "--is-ancestor", base, tip], cwd=tree, capture_output=True).returncode:
        return None
    return base, tip


def covered(path):
    return (path.startswith(CHECK_INPUTS) or path in BUILD_INPUTS
            or path.startswith(("tools/maspsx/", "tools/maspsx-patches/", "tools/asm/", "tools/disc/")))


def evidence_revisions(tree, lines, command):
    """An explicit command/result/SHA on one line; a commit-list entry is no run.

    Negative or combined-tree statements cannot establish individual trees.
    Fenced examples are removed by the caller, as are reportlint diagnostics.
    """
    found = set()
    for line in lines:
        if command not in line:
            continue
        for clause in re.split(r"(?<=[.;])\s+", line):
            if not RESULT.search(clause) or NEGATIVE.search(clause):
                continue
            if command == "make check" and re.search(r"\b(?:exit\s*[:=]?\s*|rc\s*=\s*)[1-9]\d*|\bFAIL(?:ED)?\b", clause, re.I):
                continue
            if command == "make check" and not re.search(r"\b(?:exit\s*[:=]?\s*0|rc\s*=\s*0|byte[- ]identical)\b", clause, re.I):
                continue
            # Range starts are not the revision a command ran on. Prefer the
            # explicit --head or `at SHA` binding; otherwise require one SHA.
            bound = re.search(r"--head\s+`?([0-9a-f]{7,40})\b(?!\.\.)", clause)
            if not bound:
                bound = re.search(r"\bat\s+`?([0-9a-f]{7,40})\b(?!\.\.)", clause)
            tokens = [bound[1]] if bound else list(dict.fromkeys(SHA.findall(clause)))
            if not bound and (len(tokens) != 1 or re.search(r"--(?:range|head)\b|[0-9a-f]{7,40}\.\.", clause)):
                continue
            for token in tokens:
                rev = checksummary.resolve(tree, token)
                if rev:
                    found.add(rev)
    return found


PER_COMMIT_RE = re.compile(r"(?:make check`?[^\n.]{0,90}(?:per[- ]commit|(?:each|every) commit)|"
                           r"(?:per[- ]commit|(?:each|every) commit)[^\n.]{0,90}make check)", re.I)


def asks_per_commit(lines, brief):
    """True when the brief or the report requires or claims a per-commit `make check` ([H1], [H6])."""
    return bool(PER_COMMIT_RE.search((brief or "") + "\n" + "\n".join(lines)))


def per_commit(tree, base, tip, lines, brief, runs=(), stem=None):
    """[H1] Require each covered commit's own tree, not a later combined tree. With STEM, a green run at the exact SHA in
    the task's commitgate snapshot (`.team/commitgate-<stem>.txt`, the [H6] evidence: an attributable MJS job, e.g. a retry
    after a job that died in configure) counts too (m7-h6gate1)."""
    if not asks_per_commit(lines, brief):
        return []
    checked = evidence_revisions(tree, lines, "make check")
    import commitgate
    gate = commitgate._gate()
    code_checked = set()
    # Why a code-only gate line naming exactly one commit was not accepted, per resolved SHA, so the [H1] finding says WHICH
    # condition failed (m7-carrysweep4; retrotool30 review P3).
    rejected = {}
    for line in lines:
        if not re.search(r"code[- ]only commit gate", line, re.I) or NEGATIVE.search(line):
            continue
        tokens = set(SHA.findall(line))
        summary = commitgate.GATE_SUM_RE.search(line.replace("`", ""))
        # Report rows put prose around the summary; use the gate's own grammar
        # and result parser rather than maintaining a second N/N recognizer.
        if not summary:
            summary = re.search(r"gate: [^`;,\n]+", line)
        if len(tokens) != 1:
            continue
        if not summary:
            reason = "its code-only gate line has no `gate: N/N passed` summary"
        elif not re.search(r"\bexit\s*[:=]?\s*0\b", line):
            reason = "its code-only gate line shows no `exit 0`"
        elif re.search(r"\b(?:FAIL(?:ED)?|RED|partial|timed[- ]out|cancelled|canceled)\b", line, re.I):
            reason = "its code-only gate line names a failed, red, partial, timed-out or cancelled state"
        elif commitgate.code_gate_run({"state": "done", "exit": 0}, summary[0].strip()) != 0:
            reason = f"its code-only gate summary `{summary[0].strip()}` is not every check passed"
        else:
            reason = None
        rev = checksummary.resolve(tree, tokens.pop())
        if not rev:
            continue
        if reason:
            rejected.setdefault(rev, []).append(reason)
        else:
            code_checked.add(rev)
    for run in runs:
        if (run.get("kind") == "make check" and run.get("exit") == 0
                and str(run.get("dirty")) == "0" and run.get("rev")):
            checked.add(checksummary.resolve(tree, run["rev"]) or run["rev"])
    if stem:
        snap = commitgate.default_snapshot(tree, stem)
        if snap.is_file():
            revs = {rev for rev, _ in commits(tree, base, tip)}
            try:
                checked |= {r["rev"] for r in commitgate.load_snapshot(snap, revs, tree)[0]
                            if r.get("exit") == 0 and not r.get("aborted") and r.get("rev") in revs}
            except (ValueError, OSError, AttributeError):
                pass                            # [H6] reports an unreadable snapshot
    out = []
    for rev, _ in commits(tree, base, tip):
        paths = git(tree, "diff-tree", "--no-commit-id", "--name-only", "-r", rev).splitlines()
        if rev in code_checked:
            # gate.py owns the full packer-input test, including per-revision
            # LOGO dependencies. It must inspect the report's tree.
            previous = gate.ROOT
            try:
                gate.ROOT = tree
                packer = gate.packer_commit(rev)
            finally:
                gate.ROOT = previous
            if not packer:
                checked.add(rev)
            else:
                rejected.setdefault(rev, []).append("it changes a packer input, so its green code-only gate does not count "
                                                    "(a full `make check` is needed)")
        if any(covered(p) for p in paths) and rev not in checked:
            why = rejected.get(rev)
            out.append(("H1", 1, f"commit {rev} changes make-check inputs but has no `make check` result or qualifying green code-only commit gate at its own SHA "
                        "(gate must show that rev, all checks passed and exit 0; packer inputs require full make check); "
                        + (f"rejected: {'; '.join(dict.fromkeys(why))}; " if why else "")
                        + "validate that exact tree and cite its SHA and exit-0/byte-identical result; a later combined tree does not count"))
    return out


def sections(text):
    """Candidate ### sections and explicitly named shared prerequisite blocks.

    Headings inside diff fences are source, not Markdown structure.
    """
    out, shared, group, current, fence = [], {}, "", None, False
    for number, line in enumerate(text.splitlines(), 1):
        if line.startswith("```"):
            fence = not fence
        if not fence:
            heading = re.match(r"^(#{1,3})\s+(.*)$", line)
            prereq = re.match(r"^\*\*`([^`]+)`\*\*", line)
            if heading or prereq:
                current = None
            if heading and len(heading[1]) == 2:
                group = heading[2]
            if heading and len(heading[1]) == 3:
                current = {"group": group, "id": heading[2], "line": number, "body": []}
                (shared if re.search(r"prerequisite", group, re.I) else {}).update({heading[2]: current})
                if not re.search(r"prerequisite", group, re.I):
                    out.append(current)
            if prereq:
                current = {"id": prereq[1], "line": number, "body": []}
                shared[prereq[1]] = current
        if current:
            current["body"].append(line)
    return out, shared


def diff_blocks(body):
    return re.findall(r"(?ms)^```diff[^\n]*\n(.*?)^```\s*$", "\n".join(body))


def apply_diff(text, patch, function=None):
    """Apply complete unified hunks, accepting whole-file or function-relative offsets.

    Exact old context must match, and a relocated hunk must have a unique match.
    This refuses partial/representative hunks rather than guessing missing C.
    """
    source = text.splitlines()
    lines = patch.splitlines()
    hunks = [(i, re.match(r"@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", x))
             for i, x in enumerate(lines) if x.startswith("@@")]
    if not hunks:
        if patch.strip():
            raise ValueError("diff block has no complete unified hunk")
        return text
    offset = 0
    for index, (start, match) in enumerate(hunks):
        if not match:
            raise ValueError("malformed hunk header")
        end = hunks[index + 1][0] if index + 1 < len(hunks) else len(lines)
        payload = lines[start + 1:end]
        # Markdown sometimes strips the sole context prefix on blank lines.
        payload = [" " if not x else x for x in payload if not x.startswith("\\ No newline")]
        if any(x[0] not in " +-" for x in payload):
            raise ValueError("non-diff text in hunk")
        old = [x[1:] for x in payload if x[0] in " -"]
        new = [x[1:] for x in payload if x[0] in " +"]
        if len(old) != int(match[2] or 1) or len(new) != int(match[4] or 1):
            raise ValueError("hunk line counts do not match retained source")
        expected = int(match[1]) - (1 if old else 0) + offset
        choices = [expected]
        if function:
            import decompile
            import formlint
            try:
                span = formlint.find_definition(decompile.scan_source("\n".join(source))[1], function)
            except formlint.LintError:
                # Historical/patched source may not have balanced functions.
                # Whole-file offsets and unique exact context still apply.
                span = None
            if span:
                choices.append("\n".join(source)[:span[0]].count("\n") + expected)
        at = next((n for n in choices if n >= 0 and source[n:n + len(old)] == old), None)
        if at is None:
            matches = [n for n in range(len(source) + 1) if source[n:n + len(old)] == old]
            if len(matches) != 1:
                raise ValueError("hunk old context is missing or ambiguous in BASE/prerequisites")
            at = matches[0]
        source[at:at + len(old)] = new
        offset += len(new) - len(old)
    return "\n".join(source) + "\n"


def patch_files(patch):
    """Split a multi-file diff, refusing paths outside project-authored C/headers."""
    parts = re.split(r"(?m)^--- ", patch)
    for part in parts[1:]:
        first = part.splitlines()[0]
        match = re.search(r"(?:^|/)((?:src|include)/[\w/.-]+\.[ch])(?:\s|$)", first)
        if not match or ".." in PurePosixPath(match[1]).parts:
            raise ValueError(f"unsupported source path in --- {first}")
        yield match[1], "--- " + part


class Context:
    """Read BASE includes with git, compile in memory. No checkout or temp files.

    GNU C syntax/type validation of the 32-bit NON_MATCHING/M2CTX US view,
    not the PS1 compiler, linker, measured score, or native PC build.
    """
    def __init__(self, tree, base):
        self.tree, self.base, self.cache, self.missing = tree, base, {}, {}

    def read(self, path):
        # A Context is pinned to one revision, so a path missing there stays
        # missing: remember the failure and raise the same error again
        # (include probing asks for the same absent paths many times).
        if path in self.missing:
            raise ValueError(self.missing[path])
        if path not in self.cache:
            try:
                self.cache[path] = git(self.tree, "show", f"{self.base}:{path}")
            except ValueError as error:
                self.missing[path] = str(error)
                raise
        return self.cache[path]

    def expanded(self, path, overrides, stack=()):
        if path in stack:
            return ""  # guarded recursive includes
        text = overrides[path] if path in overrides else self.read(path)
        def include(match):
            name = match[1]
            if name.startswith("/"):
                raise ValueError(f"absolute include {name} is outside the BASE context")
            choices = [posixpath.normpath(str(PurePosixPath(path).parent / name)), posixpath.normpath("include/" + name)]
            for target in choices:
                try:
                    content = self.expanded(target, overrides, (*stack, path))
                    return f'\n#line 1 "{target}"\n{content}\n#line 1 "{path}"\n'
                except ValueError:
                    continue
            # Missing inactive includes (VERSION_PC's stddef.h) are harmless;
            # the preprocessor rejects an active missing include under -nostdinc.
            return match[0]
        return re.sub(r'^\s*#\s*include\s*[<"]([^">]+)[">][^\n]*', include, text, flags=re.M)

    def compile(self, path, overrides):
        source = self.expanded(path, overrides)
        run = subprocess.run(["gcc", "-m32", "-std=gnu89", "-fsyntax-only", "-fno-builtin", "-w",
                              "-Werror=implicit-function-declaration", "-undef", "-nostdinc",
                              "-DVERSION_US", "-DNON_MATCHING", "-DM2CTX", "-x", "c", "-"],
                             cwd=self.tree, input=source, text=True, capture_output=True, timeout=45)
        return run.returncode, run.stderr


def variant_source(context, candidate, shared, unit_hint=None):
    overrides = {}
    body = "\n".join(candidate["body"])
    prerequisites = []
    for passage in re.findall(r"(?im)^Prerequisites?:\s*(.*)$", body):
        prerequisites += re.findall(r"`([^`]+)`", passage)
    blocks = []
    for key in prerequisites:
        if key not in shared:
            raise ValueError(f"missing prerequisite block `{key}`")
        blocks += diff_blocks(shared[key]["body"])
    blocks += diff_blocks(candidate["body"])
    if not blocks:
        raise ValueError("no retained diff block")
    for block in blocks:
        for path, patch in patch_files(block):
            original = overrides[path] if path in overrides else context.read(path)
            function = re.match(r"\w+", candidate["group"])
            overrides[path] = apply_diff(original, patch, function[0] if function else None)
    units = [path for path in overrides if path.startswith("src/") and path.endswith(".c")]
    if not units and all(not block.strip() for block in blocks) and unit_hint:
        units = [unit_hint]  # explicitly retained empty diff of the BASE form
    if not units:
        raise ValueError("no source unit in candidate diff")
    return overrides, units


def variants(tree, base, tip, report, changed):
    """[H3] counts/forms, [H4] reconstruct/type-check, [H5] range whitespace.

    Trigger only on changed appendices or appendix citations in retry Evidence
    cells. A changed hard log's link alone does not migrate legacy formats.
    Count grammar: explicit N measured/forms/variants/placements/reuse
    mappings. Other prose arithmetic is reported as unchecked, never inferred.
    """
    diff_base = comparison_base(tree, base, tip)
    paths = set(p for p in changed if re.fullmatch(r"docs/hard/[^/]+-variants\.md", p))
    _, rows = retrypool.section(report.splitlines(), "Retry dispositions")
    evidence_index = None
    for _, row in rows:
        cells = retrypool.cells(row)
        if "evidence" in [cell.lower() for cell in cells]:
            evidence_index = [cell.lower() for cell in cells].index("evidence")
        elif evidence_index is not None and len(cells) > evidence_index:
            paths.update(re.findall(r"docs/hard/[\w.-]+-variants\.md", cells[evidence_index]))
    logs = {}
    for path in set(p for p in changed if p.startswith("docs/hard/") and p.endswith(".md") and not p.endswith("-variants.md")):
        text = git(tree, "show", f"{tip}:{path}")
        for name in re.findall(r"[\w.-]+-variants\.md", text):
            appendix = str(PurePosixPath(path).parent / name)
            if appendix in paths:
                logs[appendix] = (path, text)
    out, notes = [], []
    contexts = {}
    for path in sorted(paths):
        text = git(tree, "show", f"{tip}:{path}")
        candidates, shared = sections(text)
        if not candidates:
            out.append(("H3", 1, f"{path}: no individual candidate sections; retain a ### section per measured form"))
        default_base = re.search(r"\bBASE\s+`?([0-9a-f]{7,40})", text)
        source_base = default_base[1] if default_base else base
        documented_bases = list(dict.fromkeys([source_base, *re.findall(r"\bBASE\s+`?([0-9a-f]{7,40})", text)]))
        hints = {}
        for candidate in candidates:
            for block in diff_blocks(candidate["body"]):
                for unit, _ in patch_files(block):
                    if unit.startswith("src/") and unit.endswith(".c"):
                        hints.setdefault(candidate["group"], set()).add(unit)
        log_path, log = logs.get(path, (path.replace("-variants.md", ".md"), None))
        if log is None:
            try:
                log = git(tree, "show", f"{tip}:{log_path}")
            except ValueError:
                log = ""
        counts = {}
        seen = set()
        for candidate in candidates:
            group = candidate["group"].split()[0]
            counts[group] = counts.get(group, 0) + 1
            body = "\n".join(candidate["body"])
            identity = (candidate["group"], candidate["id"])
            if identity in seen:
                out.append(("H3", 1, f"{path}:{candidate['line']}: duplicate form `{candidate['id']}` in `{candidate['group']}`"))
            seen.add(identity)
            # Ratios or MATCH tokens inside C/diff fences are source, not the
            # candidate's measurement. Only its surrounding prose can bind it.
            prose = re.sub(r"(?ms)^```[^\n]*\n.*?^```\s*$", "", body)
            if not re.search(r"(?:\b\d+\s*/\s*\d+|\bMATCH\b|\b\d+ differing lines)\b", prose):
                out.append(("H3", 1, f"{path}:{candidate['line']}: `{candidate['id']}` has no individual measured figure"))
            try:
                # A section may explicitly select a later reconstruction BASE.
                explicit = re.search(r"(?im)^Compile BASE:\s*`?([0-9a-f]{7,40})", body)
                errors_by_base = []
                for compile_base in [explicit[1]] if explicit else documented_bases:
                    ctx = contexts.setdefault(compile_base, Context(tree, compile_base))
                    try:
                        units_hint = hints.get(candidate["group"], set())
                        unit_hint = next(iter(units_hint)) if len(units_hint) == 1 else None
                        overrides, units = variant_source(ctx, candidate, shared, unit_hint)
                        for unit in units:
                            status, diagnostic = ctx.compile(unit, overrides)
                            if status:
                                errors = [line for line in diagnostic.splitlines() if "error:" in line]
                                raise ValueError("32-bit GNU syntax/type check: " + "; ".join(errors[:3] or diagnostic.splitlines()[:1]))
                        break
                    except ValueError as error:
                        errors_by_base.append(f"BASE {compile_base[:10]}: {error}")
                else:
                    raise ValueError("; ".join(errors_by_base))
            except (ValueError, OSError, subprocess.TimeoutExpired) as error:
                out.append(("H4", 1, f"{path}:{candidate['line']}: `{candidate['id']}` cannot be reconstructed: {error}"))
        for number, line in enumerate(log.splitlines(), 1):
            if not line.startswith("|"):
                continue
            cells = re.split(r"(?<!\\)\|", line)[1:-1]
            if len(cells) < 4 or not (name := re.search(r"`(\w+)`", cells[0])):
                continue
            function, attempt = name[1], cells[3]
            if re.match(r"\s*(?:Not attempted|Read only)", attempt, re.I):
                continue
            measured = re.search(r"\b(\d+)\s+measured\b", attempt, re.I)
            subset = re.search(r"\b(\d+)\s+(?:forms|variants|placements|(?:\w+/)*\w+ reuse mappings)\b", attempt, re.I)
            got = counts.get(function, 0)
            # A link to a subgroup (e.g. remeasured) scopes its count exactly.
            anchor = re.search(r"-variants\.md#([\w-]+)", attempt)
            if anchor:
                scoped = [c for c in candidates if re.sub(r"[^\w -]", "", c["group"]).lower().replace(" ", "-") == anchor[1]]
                if scoped:
                    got = len(scoped)
                else:
                    out.append(("H3", 1, f"{log_path}:{number}: `{function}` cites missing appendix section #{anchor[1]}"))
            reduction = re.search(rf"(?im)^Variant count:\s*`?{re.escape(function)}`?\s*=\s*(\d+)\s+\(reduced from \d+;[^\n]+\)", report)
            if reduction:
                original = int(re.search(r"reduced from (\d+)", reduction[0])[1])
                if int(reduction[1]) > original or measured and original != int(measured[1]):
                    out.append(("H3", 1, f"{log_path}:{number}: `{function}` reduction does not agree with the log's original measured count"))
            want = int(reduction[1]) if reduction else int(measured[1]) if measured else int(subset[1]) if subset else None
            exact = bool(reduction or measured)
            if (want is not None and (got != want if exact else got < want)) or (want is None and not got):
                out.append(("H3", 1, f"{log_path}:{number}: `{function}` counts {want if want is not None else 'measured'} forms; "
                            f"{path} retains {got} sections; retain every form or explicitly reduce its count and carry the missing evidence"))
            elif want is None:
                notes.append(("H3", 1, f"{log_path}:{number}: `{function}` has no explicit measured-form count; prose arithmetic is unchecked"))
        run = subprocess.run(["git", "diff", "--check", diff_base, tip, "--", path, log_path],
                             cwd=tree, capture_output=True, text=True, timeout=60)
        if run.returncode:
            out.append(("H5", 1, f"range whitespace {base[:10]}..{tip[:10]}: {run.stdout.strip() or run.stderr.strip()}"))
    return out, notes


def pre_rename(tree, base, tip, lines, brief):
    """[H2] A required pre-rename check must name an ancestor of each [sym]."""
    match = re.search(r"(?:check before you rename|pre[- ]rename checks?).*?(?=\n\s*\n|\n- \*\*|\Z)", brief or "", re.I | re.S)
    if not match:
        return []
    block = match[0]
    commands = [name for name in ("fakematch", "namepreflight") if name in block
                and not re.search(rf"{name}[^\n;()]{{0,30}}where it fits", block)]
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

def edited_functions(tree, base, tip):
    """Changed definition text, excluding comments, including identifier-only edits.

    Union changes in first-parent non-merge commits against their first parents.
    Merge-only changes, including merge-resolution edits, are out of scope;
    other lints cover resolutions. A task edit stays counted after later merges
    or after a later task commit restores it.
    Parse only touched C paths, caching each (revision, path) within this call.
    Conditional definitions that cannot be separated are an explicit error.
    """
    return set(edited_function_paths(tree, base, tip))


def edited_function_paths(tree, base, tip):
    """edited_functions as {`unit:name`: path}."""
    import decompile
    import formlint
    found = {}
    cache = {}

    def bodies(rev, path):
        key = (rev, path)
        if key in cache:
            return cache[key]
        try:
            text = git(tree, "show", f"{rev}:{path}")
        except ValueError:
            cache[key] = {}
            return cache[key]
        code, lit, _ = decompile.scan_source(text)
        lit = formlint.blank_directives(lit)[0]
        result = {}
        # Only declaration-shaped headers: a macro/call followed by a
        # control block is not another definition of that macro's name.
        headers, depth, previous = [], 0, 0
        for m in re.finditer(r"\b([A-Za-z_]\w*)\s*\(", lit):
            between = lit[previous:m.start()]
            depth += between.count("{") - between.count("}")
            previous = m.start()
            if depth == 0:
                headers.append(m[1])
        for name in set(headers) - {"if", "for", "while", "switch"}:
            try:
                span = formlint.find_definition(lit, name)
            except formlint.LintError as error:
                raise ValueError(f"{path}: {error}") from error
            if span:
                result[name] = re.sub(r"\s+", "", code[span[0]:span[2] + 1])
        cache[key] = result
        return result

    for rev, _ in commits(tree, base, tip):
        parent = git(tree, "rev-parse", f"{rev}^").strip()
        paths = git(tree, "diff", "--name-only", parent, rev, "--", "src/",
                    ":(exclude)src/pc/").splitlines()
        for path in paths:
            if not path.endswith(".c"):
                continue
            old, new = bodies(parent, path), bodies(rev, path)
            unit = path.split("/")[2] if path.startswith("src/ovl/") else path.split("/")[1]
            found.update({f"{unit}:{name}": path for name, body in new.items() if old.get(name) != body})
    return found


def rename_only_headers(tree, base, tip, path, name):
    """The headers whose member renames are the only change of `name`'s body in `path` between `base` and `tip`, or None. The
    proof is fakematch's own (m7-renameproof1 item 2; reused, not reimplemented): the function is followed back from `tip` to
    `base` along fakematch's history walk (`lint_accepted.Baseline.walk`), and every step that changed its tokens must be proved by
    `fakematch.body_change` as a shared-header member rename (the global or the per-record proof) of the same function name, with
    no refused rename. A [sym] default-name rename, a PC macro swap or any other edit returns None (that body keeps its own row)."""
    import fakematch
    import lint_accepted
    bl = lint_accepted.Baseline(str(tree))
    base_sha, tip_sha = bl.resolve(base), bl.resolve(tip)
    if not base_sha or not tip_sha:
        return None
    walk = bl.walk(path, name, tip_sha, base_sha)
    if walk is None or not walk[2]:
        return None
    headers = set()
    with lint_accepted._InRoot(str(tree)):
        for step in walk[2]:
            c, q, subject, old, new, old_def, new_def, old_text, new_text = step
            spath = bl.step_path(path, step)    # the file's earlier name for a step before a file rename (m7-filenames1)
            edits = fakematch.body_rename_edits(old_def, new_def)
            if old != new or not edits or not all(member for *_, member, _ in edits):
                return None     # not a member-access substitution: no rename proof is asked
            _, rewrite, _, refused, _, _ = fakematch.body_change(subject, old_def, new_def, old_text, new_text, spath, spath, q, c,
                                                                 old, new, base_sha)
            if (refused or rewrite is None or not rewrite[2].startswith(f"shared-header rename at {c[:12]}:")
                    or list(rewrite[0]) != list(old_def) or list(rewrite[1]) != list(new_def)):
                return None
            headers |= set(re.findall(r"\((include/[^()\s]+\.h)\)", rewrite[2]))
    return headers or None


def _names_header(text, header):
    """True when `text` names `header`: its path, its file name, or its stem as a word (`stgrec` for StgRec's rows)."""
    stem = os.path.splitext(os.path.basename(header))[0]
    return (header in text or os.path.basename(header) in text
            or re.search(rf"(?<![A-Za-z0-9_]){re.escape(stem)}(?![A-Za-z0-9_])", text, re.I) is not None)


def commit_gate(tree, base, tip, lines, brief, runs=(), stem=None):
    """[H6] SR7-Q1 (b) (user 2026-12-06): each code commit's MJS `make check` started before its next code commit.

    The evaluation is tools/commitgate.py's, over the evidence a lint can read without an MJS client (reportlint runs as an
    MJS job): the raw snapshot `commitgate.py --task ID --collect-only` wrote on the host (`.team/commitgate-<stem>.txt`:
    job records, logs, records; evaluated here, in the lint's job) and the task's retained `make check` records. A commit with no green run at all is [H1]'s finding, not repeated here; a green run with no
    recorded start time is one (collect the snapshot)."""
    if not asks_per_commit(lines, brief):
        return []
    import json
    import commitgate
    commits = commitgate.code_commits(tree, base, tip)
    revs = {sha for sha, _ct, _c in commits}
    found = []
    snap = commitgate.default_snapshot(tree, stem) if stem else None
    if snap and snap.is_file():
        try:
            found = [r for r in commitgate.load_snapshot(snap, revs, tree)[0] if r.get("rev") in revs]
        except (ValueError, OSError, AttributeError) as error:
            return [("H6", 1, f"commitgate snapshot {snap} cannot be read ({error}); rerun `tools/commitgate.py --range "
                     f"{base[:10]}..{tip[:10]} --task ID --collect-only` on the host")]
    for run in runs:
        rev = checksummary.resolve(tree, run.get("rev")) if run.get("rev") else None
        if (run.get("kind") == "make check" and run.get("exit") == 0 and str(run.get("dirty")) == "0" and rev in revs
                and not run.get("failed_closed")):
            times = next((r for r in found if r.get("job") and r.get("job") == run.get("mjs_job")), {})
            found.append({"rev": rev, "exit": 0, "job": run.get("mjs_job"), "source": run.get("path"),
                          "submitted": times.get("submitted"), "started": times.get("started")})
    # report-text evidence ([H1]'s): a run with no recorded time, so a report that cites runs without the snapshot is untimed
    found += [{"rev": rev, "exit": 0, "source": "report"} for rev in evidence_revisions(tree, lines, "make check") if rev in revs]
    rule = ("standing rule SR7-Q1 (b), user 2026-12-06: submit each code commit's MJS `make check` before your next code "
            "commit (tools/commitgate.py; a disclosed red or late run is squashed with its repair by the orchestrator)")
    out = []
    for kind, _sha, msg in commitgate.evaluate(commits, found):
        if kind == "missing" or kind in commitgate.NOTE_KINDS:      # ties and exact-SHA retries are notes (m7-h6gate1)
            continue
        fix = ("; collect the timed evidence with `tools/commitgate.py --range BASE..TIP --task ID --collect-only` on the "
               "host before reportlint"
               if kind == "untimed" else "")
        out.append(("H6", 1, f"{msg}: {rule}{fix}"))
    return out


def item_rows(tree, base, tip, brief, rows):
    """[O12] One identifiable obligation per required pool item and edited body.

    Config symbol additions identify applied data-pool entries. Explicit retry
    pool IDs include pending/excluded entries. Evidence-cell mentions cannot
    impersonate the identity of a row for a different obligation.
    """
    if not re.search(r"(?:one|a|each)\s+(?:obligation\s+)?(?:table\s+)?row\s+per\s+(?:pool|edited|function|obligation)|"
                     r"each edited body", brief or "", re.I):
        return []
    import retrypool
    try:
        _, pool, _, _ = retrypool.parse_pool(brief)
    except ValueError as error:
        return [("O12", 1, str(error))]
    diff_base = comparison_base(tree, base, tip)
    specific = re.sub(r"(?m)^\*\*Obligation table[^\n]*", "", brief or "")
    if re.search(r"(?im)^#{1,4}\s+(?:retry )?pool\b|(?:each|per) pool row", specific):
        patch = git(tree, "diff", "--unified=0", diff_base, tip, "--", "config/symbols*.txt")
        pool |= {name for name, tail in re.findall(r"(?m)^\+\s*(\w+)\s*=\s*0x[0-9a-fA-F]+\s*;([^\n]*)", patch)
                 if not re.match(r"(?:func|D|jtbl)_[0-9A-Fa-f]+$", name) and not re.search(r"\btype:func\b", tail)}
    edited = edited_function_paths(tree, base, tip)
    expected = pool | set(edited)
    # m7-renameproof1 item 2: a body whose only change in the range is a proved member rename (rename_only_headers) needs no row of
    # its own when a row names the renamed header (its path, file name or stem); every other edited body keeps its row.
    changed_headers = [h for h in git(tree, "diff", "--name-only", diff_base, tip, "--", "include/").splitlines() if h.endswith(".h")]
    named = [row.raw for row in rows if any(_names_header(row.raw, h) for h in changed_headers)]
    import lint_accepted
    provenance = []
    for item, path in sorted(edited.items()):
        if item in pool or not named:
            continue
        try:
            headers = rename_only_headers(tree, base, tip, path, item.split(":")[-1])
        except lint_accepted.ProvenanceError as error:
            # m7-filenames1fix1 (fail closed): a rename walk that cannot read git's record is a finding; the body keeps its row
            provenance.append(("O12", 1, f"`{item}`: rename provenance unreadable ({error}); its body keeps its own row"))
            continue
        if headers and any(_names_header(text, h) for text in named for h in headers):
            expected.discard(item)
    out = list(provenance)
    identities = {}
    for row in rows:
        matches = set()
        for item in expected:
            name = item.split(":")[-1]
            # A bare function is accepted only when unambiguous across units.
            candidates = [x for x in expected if x.split(":")[-1] == name]
            if re.search(rf"(?<![\w]){re.escape(item)}(?![\w])", row.requirement) or (
                    len(candidates) == 1 and re.search(rf"\b{re.escape(name)}\b", row.requirement)):
                matches.add(item)
        identities[row.line] = matches
        if len(matches) > 1 or re.search(r"\b(?:all \d+ (?:pool )?rows|pool rows \(\d+|every edited bod|edited bodies)\b",
                                        row.requirement, re.I):
            out.append(("O12", row.line, "aggregate obligation row: give each required pool item / edited function its own "
                        "identity, evidence and result; shared evidence may be referenced repeatedly"))
    singles = set().union(*(xs for xs in identities.values() if len(xs) == 1)) if identities else set()
    for item in sorted(expected - singles):
        out.append(("O12", 1, f"missing individual obligation row for `{item}`: name it in the obligation/required cell "
                    "and give its evidence and result"))
    return out

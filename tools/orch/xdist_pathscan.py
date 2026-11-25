#!/usr/bin/env python3
"""Scan tests/test_*.py for fixed paths under build/, .team/ or ~/.cache that more than one pytest-xdist run unit may write at once
(m7-parpytest1fix, review P2 #1): mergetests runs the merge's test files with `-n 8 --dist loadgroup`, which spreads the tests of a
file, and the parameter cases of one test, over the workers, and runs a module-, class- or session-scoped fixture once per worker.

A candidate is a literal fixed path (a string constant or f-string part, or a `ROOT / "build" / ...` chain) under one of those
trees, in a test file, that is
  - used by a parametrized test (its cases may run at once), or
  - used by a fixture of scope module, class, package or session (it runs once on each worker that runs one of its tests), or
  - a module-level name (or a helper's literal) that two or more tests or fixtures reach,
and whose users write something (a write_text/write_bytes/mkdir/open for writing/rmtree/unlink/touch/symlink/copy/rename call,
or a subprocess, which may write). A use that is already safe is not listed: a test or fixture in an `xdist_group`, or a path
built with PYTEST_XDIST_WORKER / worker_id / tmp_path. The scan is a heuristic over the source (no test runs): every candidate it
lists is triaged by hand (read-only use of a built program, a path no two users write, ...). Run from the repository root:

    .venv/bin/python tools/orch/xdist_pathscan.py [FILE ...]

Prints one `xdist_pathscan: FILE:LINE path=... users=... why=...` line per candidate and a last line
`xdist_pathscan: N candidate(s) in M file(s), X path(s) across files (K test files scanned)`; a path written by tests of two or
more files is listed as `xdist_pathscan: across files: path=... in FILE:LINE, ...`. Exit 0 always (report only).
"""
import ast
import sys
from pathlib import Path

TREES = ("build", ".team", ".cache", "mml-tmp")
WRITES = {"write_text", "write_bytes", "mkdir", "makedirs", "rmtree", "unlink", "touch", "symlink_to", "hardlink_to", "copy",
          "copy2", "copyfile", "copytree", "rename", "replace", "remove", "rmdir", "run", "Popen", "check_call", "check_output",
          "call", "system", "move"}
SAFE = ("PYTEST_XDIST_WORKER", "worker_id", "tmp_path", "tmpdir", "tmp_path_factory", "mkdtemp", "mkstemp", "uuid", "getpid")
ROOTS = {"ROOT", "REPO", "REPO_ROOT"}
# the build's own outputs and inputs, which the tests read (a build writes them, never two tests): not a shared write
INPUTS = ("build/us/", "build/us.", "build/pc/pc_", "build/pc-san/pc_", "build/pc/sdl3", "build/pc/build.ninja", "build/pc/obj/",
          "build/pc/functest", "build/us/MML", "build/pc/libpc")


def is_input(text):
    t = text.strip()
    return any(t.startswith(i) or t == i.rstrip("/.") for i in INPUTS) or " is not built" in t or " is missing" in t


def fixed_tree(text):
    """True when TEXT names a path under one of TREES (as its first component, after an optional ROOT or ~ part)."""
    t = text.strip().lstrip("~").lstrip("/")
    return any(t == tr or t.startswith(tr + "/") for tr in TREES) or any(f"/{tr}/" in text for tr in (".team", ".cache", "mml-tmp"))


def anchored_nodes(node, names, relocated=False):
    """The nodes inside NODE that sit in the real repository or home. The tests run with the repository as their working
    directory, so a relative path is in the repository too, unless NODE changes directory (chdir) or the path is joined to
    something else (`tmp_path / "build"`) or given to a call that runs elsewhere (cwd= other than ROOT). Anchored: a `ROOT / ...`
    chain (ROOT, REPO, REPO_ROOT, Path.home(), or a module name in NAMES), an expanduser call, and every other node that none
    of those exceptions covers; a string with whitespace is text (a file's contents), not a path."""
    out, elsewhere = set(), set()
    if relocated or "chdir" in ast.unparse(node):
        elsewhere = {id(m) for m in ast.walk(node)}
    for n in ast.walk(node):
        if isinstance(n, ast.BinOp) and isinstance(n.op, ast.Div):
            left = n
            while isinstance(left, ast.BinOp) and isinstance(left.op, ast.Div):
                left = left.left
            text = ast.unparse(left)
            if (isinstance(left, ast.Name) and (left.id in ROOTS or left.id in names)) or "home()" in text or "expanduser" in text:
                out |= {id(m) for m in ast.walk(n)}
            else:
                elsewhere |= {id(m) for m in ast.walk(n)}
        elif isinstance(n, ast.Call):
            text = ast.unparse(n.func)
            if "expanduser" in text:
                out |= {id(m) for a in n.args for m in ast.walk(a)}
            elif any(k.arg == "cwd" and ast.unparse(k.value) not in ROOTS for k in n.keywords):
                elsewhere |= {id(m) for a in n.args for m in ast.walk(a)}
        elif isinstance(n, ast.Constant) and isinstance(n.value, str) and any(c.isspace() for c in n.value):
            elsewhere.add(id(n))
        elif isinstance(n, ast.JoinedStr) and any(isinstance(v, ast.Constant) and any(c.isspace() for c in str(v.value))
                                                   for v in n.values):
            elsewhere |= {id(m) for m in ast.walk(n)}
    for n in ast.walk(node):
        if id(n) not in elsewhere:
            out.add(id(n))
    return out


def safe_nodes(node):
    """The nodes of the statements inside NODE that build their path per worker or in a temporary directory (SAFE names): a
    simple statement as a whole, a compound statement by its header (with items, for iterable, if/while test)."""
    out = set()
    for n in ast.walk(node):
        if isinstance(n, (ast.With, ast.AsyncWith)):
            parts = [i.context_expr for i in n.items]
        elif isinstance(n, (ast.For, ast.AsyncFor)):
            parts = [n.iter]
        elif isinstance(n, (ast.If, ast.While)):
            parts = [n.test]
        elif isinstance(n, ast.stmt) and not isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef, ast.Try)):
            parts = [n]
        else:
            continue
        for part in parts:
            if safe_text(ast.unparse(part)):
                out |= {id(m) for m in ast.walk(part)}
    return out


def chain(n):
    """The operands of a `a / b / c` chain, left to right."""
    if isinstance(n, ast.BinOp) and isinstance(n.op, ast.Div):
        return chain(n.left) + [n.right]
    return [n]


def literals(node, names=frozenset(), whole=False, relocated=False):
    """(line, text) of the fixed-tree path literals inside NODE that are anchored in the repository (all of them with WHOLE). The
    string parts of a `ROOT / "build" / "pc" / "x"` chain count as one path, `build/pc/x`."""
    out, used = [], set()
    anchor = anchored_nodes(node, names, relocated)
    skip = safe_nodes(node)
    for n in ast.walk(node):                    # outer chains first (ast.walk is breadth first)
        if not (isinstance(n, ast.BinOp) and isinstance(n.op, ast.Div)) or id(n) in used:
            continue
        ops = chain(n)
        for m in ast.walk(n):
            if isinstance(m, ast.BinOp):
                used.add(id(m))
        parts = []
        for o in ops[1:]:
            if isinstance(o, ast.Constant) and isinstance(o.value, str):
                parts.append(o)
            else:
                break
        if parts and (whole or id(n) in anchor) and id(n) not in skip:
            text = "/".join(o.value.strip("/") for o in parts)
            if fixed_tree(text):
                out.append((n.lineno, text))
        used |= {id(o) for o in parts}
    for n in ast.walk(node):
        if (not whole and id(n) not in anchor) or id(n) in skip or id(n) in used:
            continue
        if isinstance(n, ast.Constant) and isinstance(n.value, str) and fixed_tree(n.value):
            out.append((n.lineno, n.value))
        elif isinstance(n, ast.JoinedStr):
            parts = [v.value for v in n.values if isinstance(v, ast.Constant) and isinstance(v.value, str)]
            used |= {id(v) for v in n.values}
            if parts and fixed_tree(parts[0]):
                out.append((n.lineno, "".join(parts) + "..."))
    return [(ln, t) for ln, t in out if not is_input(t)]


def names_used(node):
    return {n.id for n in ast.walk(node) if isinstance(n, ast.Name)} | {n.attr for n in ast.walk(node) if isinstance(n, ast.Attribute)}


def writes(node):
    for n in ast.walk(node):
        if isinstance(n, ast.Call):
            f = n.func
            name = f.attr if isinstance(f, ast.Attribute) else f.id if isinstance(f, ast.Name) else ""
            if name in WRITES:
                return True
            if name == "open" and any(isinstance(a, ast.Constant) and isinstance(a.value, str) and set(a.value) & set("wax+")
                                      for a in [*n.args[1:], *[k.value for k in n.keywords if k.arg == "mode"]]):
                return True
    return False


def safe_text(src):
    return any(s in src for s in SAFE)


def decorators(fn):
    """(param case count or 0, fixture scope or None, in an xdist_group) of a def."""
    cases, scope, grouped = 0, None, False
    for d in fn.decorator_list:
        text = ast.unparse(d)
        if "xdist_group" in text:
            grouped = True
        if "parametrize" in text and isinstance(d, ast.Call) and len(d.args) >= 2:
            v = d.args[1]
            n = len(v.elts) if isinstance(v, (ast.List, ast.Tuple)) else 2
            cases = max(cases, 1) * max(n, 1)
        if "fixture" in text:
            scope = "function"
            for k in getattr(d, "keywords", []):
                if k.arg == "scope" and isinstance(k.value, ast.Constant):
                    scope = k.value.value
            if isinstance(d, ast.Call) and "params" in [k.arg for k in d.keywords]:
                cases = 2
    return cases, scope, grouped


def relocates(fn):
    text = ast.unparse(fn)
    return "chdir" in text or ("setattr" in text and ("'ROOT'" in text or "'REPO'" in text))


def scan(path):
    src = path.read_text(errors="replace")
    tree = ast.parse(src)
    mod_grouped = "xdist_group" in "".join(ast.unparse(n) for n in tree.body if isinstance(n, ast.Assign)
                                           and any(isinstance(t, ast.Name) and t.id == "pytestmark" for t in n.targets))
    defs = {}
    for n in tree.body:
        if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef)):
            defs[n.name] = n
        elif isinstance(n, ast.ClassDef):
            for m in n.body:
                if isinstance(m, (ast.FunctionDef, ast.AsyncFunctionDef)):
                    defs[f"{n.name}.{m.name}"] = m
    mod_names, plain = {}, {}
    for n in tree.body:
        if isinstance(n, (ast.Assign, ast.AnnAssign)):
            targets = n.targets if isinstance(n, ast.Assign) else [n.target]
            for t in targets:
                if isinstance(t, ast.Name) and not safe_text(ast.unparse(n)):
                    for ln, text in literals(n):
                        mod_names.setdefault(t.id, []).append((ln, text))
                    if isinstance(n.value, ast.Constant):
                        plain[t.id] = [(ln, text) for ln, text in literals(n, whole=True)]
    for name, lits in plain.items():          # "build/x" joined to ROOT later, or passed to a program run in the repo
        if lits and name not in mod_names:
            for m in ast.walk(tree):
                if isinstance(m, ast.Name) and m.id == name and id(m) in anchored_nodes(tree, set()):
                    mod_names[name] = lits
                    break
    # which defs reach a name, directly or through a helper def or a fixture argument (one level of helpers and fixtures)
    direct = {k: names_used(v) | {a.arg for a in v.args.args} for k, v in defs.items()}

    def reach(k, depth=3):
        seen = set(direct[k])
        if depth:
            for h in list(seen):
                if h in defs and h != k:
                    seen |= reach(h, depth - 1)
        return seen
    run_units = {k: v for k, v in defs.items() if k.split(".")[-1].startswith("test") or decorators(v)[1]}
    found = []
    for k, fn in run_units.items():
        cases, scope, grouped = decorators(fn)
        if grouped or mod_grouped:
            continue
        # a unit that (itself, a helper or one of its fixtures) changes directory or points a module's ROOT elsewhere works in a
        # scratch tree: only its explicit ROOT / ... paths are the repository's
        relocated = any(relocates(defs[h]) for h in reach(k) | {k} if h in defs)
        own = literals(fn, relocated=relocated)
        helpers = [h for h in reach(k) if h in defs and h != k and not decorators(defs[h])[1]]
        for h in helpers:
            own += literals(defs[h], relocated=relocated)
        multi = cases > 1 or scope in ("module", "class", "package", "session")
        w = writes(fn) or any(writes(defs[h]) for h in helpers)
        for ln, text in own:
            found.append((ln, text, k, f"param cases {cases}" if cases > 1 else f"fixture scope {scope}" if multi else
                          "used by", w))
        for name, lits in mod_names.items():
            if name in reach(k):
                for ln, text in lits:
                    found.append((ln, text, k, ("param cases " + str(cases)) if cases > 1 else
                                  f"fixture scope {scope}" if scope and scope != "function" else "shared module name " + name,
                                  w))
    # a path counts when two or more units that write reach it, or one unit that writes and runs more than once; a path of
    # several components is one path wherever its literal stands (two tests that each spell `ROOT / "build/pc/x"`)
    out = []
    by = {}
    for ln, text, k, why, w in found:
        by.setdefault(text if "/" in text.strip("/") else (ln, text), []).append((ln, k, why, w))
    for key, users in sorted(by.items(), key=lambda kv: min(u[0] for u in kv[1])):
        writers = [u for u in users if u[3]]
        multi = [u for u in writers if u[2].startswith(("param", "fixture"))]
        if len({u[1] for u in writers}) >= 2 or multi:
            text = key if isinstance(key, str) else key[1]
            out.append((min(u[0] for u in users), text, sorted({u[1] for u in writers}),
                        sorted({u[2] for u in writers if u[2] != "used by"}) or ["used by 2 or more writing tests"]))
    grouped = [k for k, fn in run_units.items() if decorators(fn)[2] or mod_grouped]
    texts = {}
    for ln, text, k, why, w in found:
        if w and isinstance(text, str) and "/" in text.strip("/") and not text.endswith("..."):
            texts.setdefault(text.rstrip("/"), []).append((ln, k))
    return out, texts, grouped


def main(argv):
    files = [Path(a) for a in argv] or sorted(Path("tests").glob("test_*.py"))
    total, hit, where = 0, 0, {}
    for f in files:
        try:
            res, texts, _ = scan(f)
        except SyntaxError as e:
            print(f"xdist_pathscan: {f}: cannot parse ({e})")
            continue
        hit += bool(res)
        for ln, text, users, why in res:
            total += 1
            us = ", ".join(users[:4]) + (f" (+{len(users) - 4})" if len(users) > 4 else "")
            print(f"xdist_pathscan: {f}:{ln} path={text!r} users={us} why={'; '.join(why)}")
        for text, uses in texts.items():
            where.setdefault(text, {})[str(f)] = uses
    # the same path written by tests of two files: mergetests runs the files of one call at once too
    cross = 0
    for text, by in sorted(where.items()):
        if len(by) >= 2:
            cross += 1
            at = ", ".join(f"{f}:{min(ln for ln, _ in uses)}" for f, uses in sorted(by.items()))
            print(f"xdist_pathscan: across files: path={text!r} in {at}")
    print(f"xdist_pathscan: {total} candidate(s) in {hit} file(s), {cross} path(s) across files ({len(files)} test files scanned)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

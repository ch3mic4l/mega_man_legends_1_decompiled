"""The accepted-findings list of devicelint and fakematch (`config/lint_accepted.yaml`; m7-linttool1fix2, orchestrator 2026-11-22 11:50).

No lint rule is relaxed for a shape a reviewer has cleared: the one finding is listed instead, exactly. An entry names

  id           the entry's name (printed as `ACCEPTED (<id>)`)
  tool         `devicelint` or `fakematch`
  rule         the finding's rule: devicelint `<Dn> <name>` (e.g. `D7 early-address`), fakematch `fakematch history` or
               `fakematch marker-body`
  file         the source file, repository-relative (`src/ovl/st09/ground_objects.c`)
  function     the function the finding names
  text         the finding's text exactly as the tool prints it after `file:line: FUNC: [rule] ` (devicelint) or `file: ` (fakematch)
               (devicelint: up to its ` -- to clear: ...` hint, which is not part of the text and is dropped if copied)
  body_sha256  the SHA-256 of the exact body the tool compares, as a token list with comments removed (`fakematch.compared_sha256`):
               devicelint the function's definition as it is now (header to closing brace; m7-gatexp1: a comment-only edit keeps the
               entry, a changed code token counts again); fakematch history the definition at the checked head.
               `--body-hash FILE FUNC` / `--history-key FILE FUNC [REV]` print it
  commits      fakematch history: the full shas, space-separated, of the finding's causal commits: the promotion and every later
               commit on the history walk that changed the definition's tokens (m7-linttool1fix3 #1). The walk at the checked head
               must give exactly this set, and the text must name each commit it cites (first 12 digits) from it
  commit       fakematch marker-body only: the full sha of the commit that changed both marker and body after promotion.
               This immutable event uses `commit` instead of `body_sha256` and `commits`; `--marker-body-key FILE FUNC [REV]`
               prints its exact key, or exits 2 when REV has no such event for FILE/FUNC
  review       the reviewer verdict file that cleared the finding (it must exist; in an MJS job, its published copy, checked by hash:
               tools/mjs/verdicts.py)
  ruling       the orchestrator ruling that accepted it

A finding matches an entry only when tool, rule, file, function and text are all equal and the body hash (and, for a history finding,
the causal commit set) still holds; then the tool prints it as `ACCEPTED (<id>): ...` and does not count it. If the compared body
changes by one token (comments and whitespace are no tokens), the text changes (a line shift in the message included) or a later commit changes the
definition, the finding counts again, even when the printed first-difference excerpt is the same (m7-linttool1fix3 #1: never a match on
commit reachability alone). Nothing else is accepted.
Marker/body entries accept only the exact file, function, text and full event commit. They never accept a later event or a
separate body-history finding, even for the same function.

The file is a restricted YAML subset read with the standard library (devicelint is stdlib-only): `#` comment lines, and a list of
mappings written `- key: "value"` / `  key: "value"`, every value a double-quoted JSON string. It is read only when a finding is about
to be printed. A missing file is an empty list; any other defect (an unknown or missing field, an empty value, a duplicate id, a
review file that does not exist, a bad hash or sha) is a load error (exit 2).
"""
import functools
import json
import os
import re
import subprocess

PATH = os.path.join("config", "lint_accepted.yaml")
DEVICE_HINT = " -- to clear: "     # devicelint prints this after a finding's text (m7-reportfill1); an entry copied with it still matches
COMMON = ("id", "tool", "rule", "file", "function", "text", "review", "ruling")
MARKER_BODY_RULE = "fakematch marker-body"
HISTORY_KEYS = {"fakematch history": ("body_sha256", "commits"), MARKER_BODY_RULE: ("commit",)}
KEYED = {"devicelint": ("body_sha256",), "fakematch": ()}


class LoadError(Exception):
    pass


def parse(text, where=PATH):
    """[{key: value}] of the restricted subset; LoadError on anything outside it."""
    out = []
    for n, line in enumerate(text.split("\n"), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        m = re.fullmatch(r"(- |  )([a-z0-9_]+): (\".*\")\s*", line)
        if not m:
            raise LoadError(f"{where}:{n}: not `- key: \"value\"` or `  key: \"value\"`")
        try:
            value = json.loads(m.group(3))
        except ValueError as e:
            raise LoadError(f"{where}:{n}: value is not a JSON string: {e}") from None
        if not isinstance(value, str):
            raise LoadError(f"{where}:{n}: value is not a string")
        if m.group(1) == "- ":
            out.append({})
        elif not out:
            raise LoadError(f"{where}:{n}: a field before the first `- ` entry")
        if m.group(2) in out[-1]:
            raise LoadError(f"{where}:{n}: field {m.group(2)} given twice")
        out[-1][m.group(2)] = value
    return out


def validate(entries, where=PATH, root="."):
    ids = set()
    for e in entries:
        name = e.get("id") or "?"
        tool = e.get("tool")
        if tool not in KEYED:
            raise LoadError(f"{where}: entry {name}: tool must be devicelint or fakematch, not {tool!r}")
        if tool == "fakematch" and e.get("rule") not in HISTORY_KEYS:
            raise LoadError(f"{where}: entry {name}: fakematch rule must be `fakematch history` or `{MARKER_BODY_RULE}`")
        want = set(COMMON) | set(HISTORY_KEYS[e["rule"]] if tool == "fakematch" else KEYED[tool])
        if set(e) != want:
            missing, extra = sorted(want - set(e)), sorted(set(e) - want)
            raise LoadError(f"{where}: entry {name}: " + "; ".join(
                ([f"missing {', '.join(missing)}"] if missing else []) + ([f"unknown {', '.join(extra)}"] if extra else [])))
        for k, v in e.items():
            if not v.strip():
                raise LoadError(f"{where}: entry {name}: {k} is empty")
        if name in ids:
            raise LoadError(f"{where}: entry id {name} given twice")
        ids.add(name)
        if "body_sha256" in e and not re.fullmatch(r"[0-9a-f]{64}", e["body_sha256"]):
            raise LoadError(f"{where}: entry {name}: body_sha256 is not 64 lower-case hex digits")
        if "commits" in e and not all(re.fullmatch(r"[0-9a-f]{40}", c) for c in e["commits"].split(" ")):
            raise LoadError(f"{where}: entry {name}: commits is not a list of full 40-digit shas, one space apart")
        if "commits" in e and len(set(e["commits"].split())) != len(e["commits"].split()):
            raise LoadError(f"{where}: entry {name}: a commit is given twice in commits")
        if "commit" in e and not re.fullmatch(r"[0-9a-f]{40}", e["commit"]):
            raise LoadError(f"{where}: entry {name}: commit is not a full 40-digit lower-case sha")
        if tool == "devicelint" and not re.fullmatch(r"D\d+ [\w-]+", e["rule"]):
            raise LoadError(f"{where}: entry {name}: rule must be `<Dn> <name>`")
        review = e["review"] if os.path.isabs(e["review"]) else os.path.join(root, e["review"])
        if not os.path.isfile(review) and not published_verdict(e["review"], where, name):
            raise LoadError(f"{where}: entry {name}: no reviewer verdict file {e['review']}")
    return entries


def published_verdict(review, where, name):
    """In an MJS job (`MML_VERDICTS` set by tools/mjs/run.py): True when the job's content-addressed manifest names `review` and both the
    manifest and the file's bytes match their hashes (tools/mjs/verdicts.py, docs/mjs.md). Outside a job: False. A hash mismatch is a
    load error; the rule itself (the verdict file must exist, unchanged) is the same."""
    if not os.environ.get("MML_VERDICTS"):
        return False
    import importlib.util
    spec = importlib.util.spec_from_file_location("mjs_verdicts", os.path.join(os.path.dirname(os.path.abspath(__file__)), "mjs", "verdicts.py"))
    verdicts = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(verdicts)
    try:
        return verdicts.resolve(review) is not None
    except verdicts.VerdictError as err:
        raise LoadError(f"{where}: entry {name}: {err}") from None


def body_sha256(source_text, func):
    """SHA-256 (hex) of `func`'s definition in `source_text` (decoded latin-1, as devicelint reads it), or None: devicelint's span of it
    (header to closing brace) as fakematch's token list, comments removed (`fakematch.compared_sha256`), so a comment-only edit (a
    naming pass) keeps the entry and a changed code token counts again (m7-gatexp1; before: the raw bytes, comments included)."""
    import devicelint      # here: devicelint imports this module
    import fakematch
    f = devicelint.Src(source_text).funcs.get(func)
    if not f:
        return None
    return fakematch.compared_sha256([(k, t) for k, t, _line in fakematch.tokens(source_text[f[1]:f[3] + 1])])


class Accepted:
    """The list, read on first use from `path` (relative paths against `root`)."""

    def __init__(self, path=PATH, root="."):
        self.path, self.root, self._entries = path, root, None

    def entries(self):
        if self._entries is None:
            p = self.path if os.path.isabs(self.path) else os.path.join(self.root, self.path)
            if not os.path.isfile(p):
                self._entries = []
            else:
                with open(p, encoding="utf-8") as fh:
                    self._entries = validate(parse(fh.read(), self.path), self.path, self.root)
        return self._entries

    def device(self, path, func, rule, text, source_text):
        """The id of the devicelint entry that accepts this finding, or None. `rule` is `<Dn> <name>`."""
        path = os.path.normpath(path)
        cands = [e for e in self.entries() if e["tool"] == "devicelint" and e["rule"] == rule and os.path.normpath(e["file"]) == path
                 and e["function"] == func and e["text"].split(DEVICE_HINT, 1)[0] == text]
        if not cands:
            return None
        digest = body_sha256(source_text, func)
        for e in cands:
            if e["body_sha256"] == digest:
                return e["id"]
        return None

    def history(self, path, func, text, trace):
        """The id of the fakematch history entry that accepts the finding `text` (as printed after `file: `), or None. `trace` is
        what fakematch.body_findings recorded for the function: `body` (compared_sha256 of the compared body) and `commits` (the
        causal commits); with no trace (a walk that never reached the promotion) nothing matches."""
        path = os.path.normpath(path)
        if not trace or "body" not in trace:
            return None
        walk = set(trace["commits"])
        for e in self.entries():
            if (e["tool"] == "fakematch" and e["rule"] == "fakematch history"
                    and os.path.normpath(e["file"]) == path and e["function"] == func and e["text"] == text
                    and e["body_sha256"] == trace["body"] and set(e["commits"].split()) == walk
                    and cited(text) <= {c[:12] for c in walk}):
                return e["id"]
        return None

    def marker_body(self, path, func, text, commit):
        """The id accepting this exact marker/body event, independent of the checked head's current body."""
        path = os.path.normpath(path)
        for e in self.entries():
            if (e["tool"] == "fakematch" and e["rule"] == MARKER_BODY_RULE and os.path.normpath(e["file"]) == path
                    and e["function"] == func and e["text"] == text and e["commit"] == commit):
                return e["id"]
        return None


def cited(text):
    """The 12-digit commit prefixes a history finding names (`at X`, `in X`, `X^`)."""
    return set(re.findall(r"(?<![0-9a-f])([0-9a-f]{12})(?![0-9a-f])", text))


def history_key(path, func, rev="HEAD"):
    """(body_sha256, [causal commits], [messages]) of `func` in `path` at `rev`, as fakematch --check --range computes them."""
    import fakematch
    text = fakematch.git_show(rev, path) or ""
    trace = {}
    msgs = fakematch.body_findings(path, func, text, rev, notices=[], base=None, trace=trace)
    return trace.get("body"), list(trace.get("commits", ())), msgs


def marker_body_key(path, func, rev="HEAD"):
    """The immutable event key for FILE/FUNC at REV, or None when that commit has no matching event."""
    import fakematch
    shas = fakematch.git_lines("rev-parse", "--verify", f"{rev}^{{commit}}")
    if not shas or not fakematch.git_lines("rev-parse", f"{shas[0]}^@"):
        return None
    for p, name, commit in fakematch.marker_body_events(f"{shas[0]}^1", shas[0]):
        if os.path.normpath(p) == os.path.normpath(path) and name == func:
            return {"tool": "fakematch", "rule": MARKER_BODY_RULE, "file": p, "function": name,
                    "text": fakematch.marker_body_text(name, commit), "commit": commit}
    return None


# --- the baseline (user 2026-11-26 "Baseline them"; m7-lintbase1) -------------------------------------------------------------------
#
# The findings the gating range lints report on master at one revision (BASE) are an accepted baseline. Each entry names one exact
# finding, keyed like the hand entries above by the function's compared body: the SHA-256 of its definition's token list at BASE
# (`fakematch.compared_sha256`, comments removed, so a new comment changes nothing). A range check skips a finding (prints it as
# `BASELINE (<id>): ...`, not counted, and counts it in its summary line) only when
#   - an entry of the same tool, rule and file holds it, and the body at the entry's BASE still has the entry's hash;
#   - the checked function, followed back from HEAD along fakematch's history walk (`Baseline.walk`), reaches BASE as the entry's
#     function with that body, and every commit after BASE that changed its definition's tokens is proved rename-only on its own by
#     fakematch's whole proof, `fakematch.body_change` (m7-lintbase1fix #1): the shared-header member rename proof over the PS1 and
#     PC preprocessed units, or a `[sym]` commit's default-name renames with their scoped symbol rows, never one touching a member,
#     tag or typedef name (`sym_shared_names`), with no refused own, callee or global rename. An edit, then a restore, is two
#     unproved steps: the finding counts again even though the body at HEAD is BASE's. One exception (GB-Q1, user 2026-11-30): a
#     give-back that exactly undoes the newest still-kept proved rename of the same walk (a net-zero pair: tokens and name before
#     the rename = after the give-back) is proved with it, and the pair drops out; a lone give-back or a partial undo counts;
#   - the finding's text is the entry's with each step's map applied, oldest first, and line numbers counted from the definition's
#     first line;
#   - fakematch history: the walk's causal commits at HEAD are the entry's exactly, plus only commits of those proved steps (the exact
#     history key; m7-lintbase1fix #2).
# Whole-tree fakematch split-cast checks use the same proof against checkout HEAD (in a staged `--no-commit` merge, against MERGE_HEAD
# when the definition is MERGE_HEAD's exactly and not HEAD's: t657); an uncommitted body edit also counts again.
# A changed body token, a changed text or an unproven step makes the finding count again, as for the hand entries. The PS1 bytes are
# the commit's own `make check` (byte-identical before every commit), not this list's. Generated: `lint_accepted.py --baseline REV`.

BASELINE_DIR = os.path.join("config", "lint_baseline")
BASELINE_RULING = "user 2026-11-26 Baseline them"
BASELINE_TOOLS = ("devicelint", "extentlint", "fakematch", "formlint")
RENAME_HOPS = 8         # file renames a baseline walk follows (m7-filenames1); one more ends it (fail closed)
# The git record forms the rename walk reads (m7-filenames1fix1, review finding 3: fail closed). `git diff --name-status -M` prints a
# rename or copy as `<R|C><score>` TAB old TAB new, the score git's similarity index formatted "%03d" (000-100; git diff.c
# diff_flush_raw, documented in git-diff(1) "Raw output format"); `git rev-list --parents -n 1 C` prints one line "C [parent ...]".
# Any other record is a ProvenanceError: never a silent fallback to another path, never read as "no rename".
NAME_STATUS_RE = re.compile(r"([RC])([0-9]{3})")
SHA_RE = re.compile(r"[0-9a-f]{40}")


class ProvenanceError(LoadError):
    """A git command of the rename walk failed, or printed a record outside the forms it accepts (fail closed: the lint stops)."""


def _run_git(*args):
    """The one git child of the rename walk's checked reads (a test makes one subcommand exit non-zero here)."""
    return subprocess.run(["git", *args], capture_output=True, text=True)


def git_text(*args):
    """git's stdout; ProvenanceError when git exits non-zero (its status is never read as an empty answer)."""
    r = _run_git(*args)
    if r.returncode != 0:
        raise ProvenanceError(f"git {' '.join(args[:3])} ... exited {r.returncode}: {r.stderr.strip()[:200]}")
    return r.stdout


def git_out(*args):
    """git's stdout lines (`git_text`)."""
    return git_text(*args).splitlines()


# The rename-following history walk reads git through the checked helpers below, never through fakematch's git_lines / git_show /
# file_graph / is_ancestor, which read a failed child as "no lines", "no file" or "not an ancestor" (m7-filenames1fix2, review
# finding 1). Those helpers keep their behaviour for their other callers.
LOG_FORMAT = "%H%x00%P%x00%s"       # one record per line: commit, its (rewritten) parents space-separated, subject


def history_graph(rev, path):
    """{commit: ([parent, ...], subject)} of the commits that changed `path` up to `rev`, children before parents (`git log
    --topo-order --parents`, git's simplified history of the file with rewritten parents; fakematch.file_graph's form). Accepted
    records (git-log(1) PRETTY FORMATS: %H, %P, %s joined by %x00): exactly three fields, the first a full commit sha seen once,
    the second empty (the file's first commit) or full shas separated by single spaces. The whole output must be closed: every
    parent appears as a record after its child (topo order). A failed child, any other record, a parent out of order or missing
    (partial history) is a ProvenanceError. An empty output of a successful git means the file has no history at `rev`: {}."""
    text = git_text("log", "--topo-order", "--parents", f"--format={LOG_FORMAT}", rev, "--", path)
    if text and not text.endswith("\n"):
        raise ProvenanceError(f"git log of {path}: output cut off (no newline after its last record)")
    out, order = {}, {}
    for i, ln in enumerate(text[:-1].split("\n") if text else []):
        f = ln.split("\x00")
        if len(f) != 3:
            raise ProvenanceError(f"git log of {path}: record {i + 1} has {len(f)} fields, want 3: {ln[:120]!r}")
        h, ps, subj = f
        parents = ps.split(" ") if ps else []
        if not SHA_RE.fullmatch(h) or not all(SHA_RE.fullmatch(q) for q in parents):
            raise ProvenanceError(f"git log of {path}: record {i + 1} is not 'sha NUL parents NUL subject': {ln[:120]!r}")
        if h in out:
            raise ProvenanceError(f"git log of {path}: commit {h[:12]} printed twice")
        out[h], order[h] = (parents, subj), i
    for h, (parents, _) in out.items():
        for q in parents:
            if q not in order:
                raise ProvenanceError(f"git log of {path}: partial history, parent {q[:12]} of {h[:12]} is not in the log")
            if order[q] <= order[h]:
                raise ProvenanceError(f"git log of {path}: parent {q[:12]} printed before its child {h[:12]} (order)")
    return out


def show_file(rev, path):
    """`path`'s text at `rev`, or None when `rev`'s tree does not hold `path` (`git ls-tree` prints nothing: a legitimate
    absence). A failed show of a file the tree holds, or a failed ls-tree, is a ProvenanceError."""
    r = _run_git("show", f"{rev}:{path}")
    if r.returncode == 0:
        return r.stdout
    if git_text("ls-tree", "-z", "--full-tree", rev, "--", path) == "":
        return None
    raise ProvenanceError(f"git show {rev[:12]}:{path} exited {r.returncode} although the tree holds it: {r.stderr.strip()[:200]}")


_ANCESTOR = {}


def is_ancestor(before, after):
    """`git merge-base --is-ancestor before after`: exit 0 = True, exit 1 = False, any other exit (a bad revision, a git error)
    is a ProvenanceError, never "not an ancestor"."""
    key = (os.getcwd(), before, after)      # the repository the walk reads (its _InRoot) is part of the key
    if key in _ANCESTOR:
        return _ANCESTOR[key]
    r = _run_git("merge-base", "--is-ancestor", before, after)
    if r.returncode not in (0, 1):
        raise ProvenanceError(f"git merge-base --is-ancestor {before[:12]} {after[:12]} exited {r.returncode}: "
                              f"{r.stderr.strip()[:200]}")
    if SHA_RE.fullmatch(before) and SHA_RE.fullmatch(after):
        _ANCESTOR[key] = r.returncode == 0          # only full shas are cached: a name may move; errors are never cached
    return r.returncode == 0


def parse_name_status(line):
    """(status letter, score, old path, new path) of one `git diff --name-status -M` rename/copy record; ProvenanceError on any
    other form: a status other than R/C, a score that is not three digits 000-100, a field missing or extra, an empty or quoted
    (core.quotePath) path."""
    f = line.split("\t")
    m = NAME_STATUS_RE.fullmatch(f[0])
    if m is None or int(m.group(2)) > 100:
        raise ProvenanceError(f"git name-status record with an unknown status {f[0]!r}: {line!r}")
    if len(f) != 3:
        raise ProvenanceError(f"git name-status record with {len(f)} fields, want 3: {line!r}")
    if any(not x or x.startswith('"') for x in f[1:]):
        raise ProvenanceError(f"git name-status record with an empty or quoted path: {line!r}")
    return m.group(1), int(m.group(2)), f[1], f[2]


def parents_of(commit):
    """[parent, ...] of `commit` (a full sha) from `git rev-list --parents -n 1`: exactly one line, its first field `commit`, every
    field a full sha; ProvenanceError otherwise."""
    lines = git_out("rev-list", "--parents", "-n", "1", commit)
    if len(lines) != 1:
        raise ProvenanceError(f"git rev-list --parents -n 1 {commit}: {len(lines)} lines, want 1")
    f = lines[0].split()
    if not f or f[0] != commit or not all(SHA_RE.fullmatch(x) for x in f):
        raise ProvenanceError(f"git rev-list --parents -n 1 {commit}: unexpected record {lines[0]!r}")
    return f[1:]
BASELINE_FIELDS = ("id", "kind", "tool", "rule", "file", "function", "text", "body_sha256", "base", "ruling")
LINE_RE = re.compile(r"\b(lines?) (\d+(?:(?:, | and |-)\d+)*)")
WORD_RE = re.compile(r"\b[A-Za-z_]\w*\b")


def norm_text(text, start):
    """`text` with each `line N` / `lines N, M` counted from line `start` (the definition's first line): `line +K`."""
    return LINE_RE.sub(lambda m: m.group(1) + " " + re.sub(r"\d+", lambda d: f"+{int(d.group()) - start}", m.group(2)), text)


HINT_RE = re.compile(r"; (no shared-header rename proof at ([0-9a-f]{12}): .*?; split the rename into its own commit)"
                     r"(?=; no shared-header rename proof at [0-9a-f]{12}: |\Z)", re.S)


def split_hints(text):
    """(head, [(commit12, hint)]) of a fakematch history finding: the text before its first `; no shared-header rename proof at C: ...;
    split the rename into its own commit` clause (fakematch.promotion_finding's `hints`) and each such clause in order; None when the
    rest after the head is not wholly such clauses (another shape: no split, fail closed)."""
    k = text.find("; no shared-header rename proof at ")
    if k < 0:
        return text, []
    out, pos = [], k
    while pos < len(text):
        m = HINT_RE.match(text, pos)
        if m is None:
            return None
        out.append((m.group(2), m.group(1)))
        pos = m.end()
    return text[:k], out


def hints_carried(base_text, maps, head_text, proved):
    """m7-lintrename1 (class (a)): a fakematch history finding's text names, after its body difference, a `no shared-header rename
    proof at C` hint for every step since the promotion that had a rename-shaped edit, even a step the rename proof then accepted (a
    [sym] callee rename by its scoped symbol rows). So a step after the entry's base that `_proof` proved adds a hint and the text
    no longer equals the entry's. True when the texts differ only that way: the head part (the body difference) is the entry's
    renamed by the proved `maps`, and the hints are hints of `proved` commits (the steps after the base) only, newest first as
    fakematch lists them, followed by the entry's own, verbatim (they name commits before its base, whose historical edits the later
    maps do not rewrite). Anything else (a
    hint of a commit that is no proved step, a hint of the entry's gone or changed, another body difference) is False."""
    old, new = split_hints(base_text), split_hints(head_text)
    if old is None or new is None:
        return False
    want = old[0]
    for m in maps:
        want = renamed_text(want, m)
    extra = len(new[1]) - len(old[1])       # fakematch lists the hints newest first: the steps after the base lead
    if want != new[0] or extra < 0 or new[1][extra:] != old[1]:
        return False
    short = {c[:12] for c in proved}
    return all(c in short for c, _ in new[1][:extra])


# m7-lintrename1 (class (a)): the widths at which a lint cuts a quoted source line in its finding text (extentlint's rule 8 /
# 8b `{line[:90]}`, devicelint D15's `{rhs[:60]}`). A rename that lengthens a name before the cut moves the cut, so the renamed
# base text runs on past where the head's quote stops. A fixed table (the tools' own format strings), not read from the texts.
QUOTE_WIDTH = {"extentlint": 90, "devicelint": 60}


def clipped_equal(want, have, width):
    """True when the finding text `have` is `want` (a base finding's text, renamed) save for quotes the lint cut at `width`: split
    on backquotes, both have the same number of parts, and each part is equal, or is a quote (an odd part) of exactly `width`
    characters in `have` that starts `want`'s part (`want`'s runs on: the rename lengthened the line). Anything else is False: a
    shorter head quote that differs (an uncut line must be equal), a base quote shorter than the head's cut one (its tail past the
    base's own cut is unknown), another part changed, no width for the tool (None)."""
    if not width:
        return False
    a, b = want.split("`"), have.split("`")
    if len(a) != len(b):
        return False
    for i, (x, y) in enumerate(zip(a, b)):
        if x == y:
            continue
        if not (i % 2 and len(y) == width and len(x) > width and x.startswith(y)):
            return False
    return True


def renamed_text(text, mapping):
    """`text` with every identifier word of `mapping` replaced at once (a key `x[0]`, ruling 8's pad collapse: the use `x[0]`)."""
    if not mapping:
        return text
    pads = {k[:-3]: v for k, v in mapping.items() if k.endswith("[0]")}
    if pads:
        text = re.sub(r"\b(" + "|".join(map(re.escape, pads)) + r")\s*\[\s*0\s*\]", lambda m: pads[m.group(1)], text)
    return WORD_RE.sub(lambda m: mapping.get(m.group(0), m.group(0)), text)


def definition(text, func):
    """(token list, first line) of `func`'s definition in `text` (fakematch's lexer and choice: the NON_MATCHING one when there are
    several), or None."""
    import fakematch
    d = fakematch.pick_definition(fakematch.definitions(text or ""), func)
    return (d[0], d[1]) if d else None


def definition_sha(text, func):
    """The baseline key of `func` in `text`: compared_sha256 of its definition's tokens, or None."""
    import fakematch
    d = definition(text, func)
    return fakematch.compared_sha256(d[0]) if d else None


@functools.lru_cache(maxsize=64)
def spans(text):
    """[(first line, last line, name)] of the function definitions of `text` (fakematch's lexer)."""
    import fakematch
    toks = fakematch.tokens(text or "")
    out, depth, i, n = [], 0, 0, len(toks)
    while i < n:
        kind, tok, line = toks[i]
        if kind == "pp":
            i += 1
            continue
        if tok == "{":
            depth += 1
        elif tok == "}":
            depth = max(0, depth - 1)
        elif depth == 0 and kind == "id" and i + 1 < n and toks[i + 1][1] == "(" and tok not in fakematch.FIXED_IDS:
            j, par = i + 1, 0
            while j < n:
                par += {"(": 1, ")": -1}.get(toks[j][1], 0) if toks[j][0] != "pp" else 0
                if par == 0:
                    break
                j += 1
            if j + 1 < n and toks[j + 1][1] == "{":
                k, b = j + 1, 0
                while k < n:
                    if toks[k][0] != "pp":
                        b += {"{": 1, "}": -1}.get(toks[k][1], 0)
                        if b == 0:
                            break
                    k += 1
                h = i
                while h > 0 and toks[h - 1][0] != "pp" and toks[h - 1][1] not in (";", "}"):
                    h -= 1
                out.append((toks[h][2], toks[min(k, n - 1)][2], tok))
                i = k + 1
                continue
        i += 1
    return tuple(out)


def enclosing(text, line):
    """The function whose definition holds `line` of `text`, or None."""
    for a, b, name in spans(text):
        if a <= line <= b:
            return name
    return None


def scope_name(path):
    """The baseline file's part for a source path (each committed file stays under 512 KiB): `ovl.<overlay>`, `logo`, and for main and
    the PC layer one file per source, `main.<stem>`, `pc.<dir>.<stem>` (else `other`)."""
    p = os.path.normpath(path)
    m = re.match(r"src/ovl/([^/]+)/", p)
    if m:
        return f"ovl.{m.group(1)}"
    if p.startswith("src/logo/"):
        return "logo"
    m = re.match(r"src/(main|pc)/(.+)\.c$", p)
    return f"{m.group(1)}.{m.group(2).replace('/', '.')}" if m else "other"


def validate_baseline(entries, where):
    for e in entries:
        name = e.get("id") or "?"
        if e.get("kind") != "baseline":
            raise LoadError(f"{where}: entry {name}: kind must be baseline")
        tool = e.get("tool")
        if tool not in BASELINE_TOOLS:
            raise LoadError(f"{where}: entry {name}: tool must be one of {', '.join(BASELINE_TOOLS)}, not {tool!r}")
        want = set(BASELINE_FIELDS) | ({"commits"} if tool == "fakematch" else set())
        if set(e) != want:
            missing, extra = sorted(want - set(e)), sorted(set(e) - want)
            raise LoadError(f"{where}: entry {name}: " + "; ".join(
                ([f"missing {', '.join(missing)}"] if missing else []) + ([f"unknown {', '.join(extra)}"] if extra else [])))
        for k, v in e.items():
            if not v.strip():
                raise LoadError(f"{where}: entry {name}: {k} is empty")
        if e["ruling"] != BASELINE_RULING:
            raise LoadError(f"{where}: entry {name}: ruling must be {BASELINE_RULING!r}")
        if not re.fullmatch(r"[0-9a-f]{64}", e["body_sha256"]):
            raise LoadError(f"{where}: entry {name}: body_sha256 is not 64 lower-case hex digits")
        if not re.fullmatch(r"[0-9a-f]{40}", e["base"]):
            raise LoadError(f"{where}: entry {name}: base is not a full 40-digit sha")
        if tool == "fakematch":
            if e["rule"] == "ps1-split":
                if e["commits"] != "-":
                    raise LoadError(f"{where}: entry {name}: ps1-split commits must be `-` (an exact-body finding)")
            elif not all(re.fullmatch(r"[0-9a-f]{40}", c) for c in e["commits"].split(" ")):
                raise LoadError(f"{where}: entry {name}: commits is not a list of full 40-digit shas, one space apart")
        if scope_name(e["file"]) != os.path.basename(where).split(".", 1)[1].rsplit(".", 1)[0].removesuffix(".split"):
            raise LoadError(f"{where}: entry {name}: file {e['file']} is not of this file's scope")
        if not os.path.basename(where).startswith(tool + "."):
            raise LoadError(f"{where}: entry {name}: a {tool} entry in another tool's file")
    return entries


# How each tool decodes a source file (devicelint latin-1, the others UTF-8): the baseline reads the BASE text the same way.
CODEC = {"devicelint": "latin-1"}


class _InRoot:
    """Run fakematch's git helpers (which use the process's directory) in `root`."""

    def __init__(self, root):
        self.root, self.was = root, None

    def __enter__(self):
        if os.path.abspath(self.root) != os.getcwd():
            self.was = os.getcwd()
            os.chdir(self.root)

    def __exit__(self, *exc):
        if self.was is not None:
            os.chdir(self.was)


def _git(root, *args, codec="latin-1"):
    import subprocess
    r = subprocess.run(["git", *args], cwd=root, capture_output=True)
    return r.stdout.decode(codec, errors="replace") if r.returncode == 0 else None


class Baseline:
    """The baseline files `config/lint_baseline/<tool>.<scope>.yaml` (relative to `root`), read on first use. `skipped` counts the
    findings `match` took; `taken` holds their entry ids (for `stale`)."""

    def __init__(self, root=".", directory=BASELINE_DIR):
        self.root, self.dir, self._entries, self.skipped = root, directory, None, 0
        self._show, self._rev, self._walks, self._steps = {}, {}, {}, {}
        self._step_paths, self._base_paths = {}, {}  # m7-filenames1: the file a walk step / the walk's base reads, when renamed
        self.taken, self._swaps = set(), set()
        self.range_base, self.inherited = None, 0     # a RangeBase (`--range`): the findings at the range's comparison base

    def entries(self):
        if self._entries is None:
            d = self.dir if os.path.isabs(self.dir) else os.path.join(self.root, self.dir)
            out, ids = [], set()
            for fn in sorted(os.listdir(d)) if os.path.isdir(d) else ():
                if not fn.endswith(".yaml"):
                    continue
                where = os.path.join(self.dir, fn)
                with open(os.path.join(d, fn), encoding="utf-8") as fh:
                    got = validate_baseline(parse(fh.read(), where), where)
                for e in got:
                    if e["id"] in ids:
                        raise LoadError(f"{where}: entry id {e['id']} given twice")
                    ids.add(e["id"])
                out += got
            self._entries = out
        return self._entries

    def show(self, rev, path, codec="utf-8"):
        key = (rev, path, codec)
        if key not in self._show:
            self._show[key] = _git(self.root, "show", f"{rev}:{path}", codec=codec)
        return self._show[key]

    def resolve(self, rev):
        if rev not in self._rev:
            out = _git(self.root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}")
            self._rev[rev] = out.strip() if out else None
        return self._rev[rev]

    def working_rev(self, path, func, tokens, codec="utf-8"):
        """The commit a working tree's definition of `func` (`tokens`) is followed back from: the checkout HEAD; during a staged merge
        (MERGE_HEAD set: the merge gate's `git merge --no-ff --no-commit`, tools/orch/mergetip.sh) MERGE_HEAD when the definition is
        not HEAD's but is MERGE_HEAD's exactly, so the staged merge gets the committed merge's verdict (whose history walk follows the
        parent holding that definition; t657). A definition that is neither parent's (a body both sides changed, a working-tree edit)
        keeps HEAD, where `proof` refuses it: no proof from a tree that is neither parent's."""
        head = self.resolve("HEAD")
        if head is None:
            return None
        at = definition(self.show(head, path, codec) or "", func)
        if at is not None and list(at[0]) == list(tokens):
            return head
        merge = self.resolve("MERGE_HEAD")
        if merge is not None:
            at = definition(self.show(merge, path, codec) or "", func)
            if at is not None and list(at[0]) == list(tokens):
                return merge
        return head

    def walk(self, path, func, head, base):
        """(name, definition tokens, steps) of `func` in `path` followed back from `head` along fakematch's history walk (git's
        simplified history of the file, the function found in each parent by name or by its place: `fakematch.predecessor`) to the
        first commit that is `base` or in its history: its name and definition there, and the steps after `base` that changed the
        definition's tokens, newest first: (commit, parent, subject, old name, new name, old definition, new definition, old text,
        new text). None when the walk leaves the file or meets no definition (INCLUDE_ASM) before `base`. A file rename is followed
        (m7-filenames1): a commit whose only source of `path` is one git rename of another C file of the same scope, with the
        function's name and definition unchanged across it, continues the walk in that file (`renamed_from`); the steps before it
        read that file (`step_path`), and so does the base (`base_path`). Any other way into the file ends the walk (None)."""
        key = (path, func, head, base)
        if key in self._walks:
            return self._walks[key]
        with _InRoot(self.root):
            out = self._walk(path, func, head, base)
        self._walks[key] = out
        return out

    def _walk(self, path, func, head, base):
        import fakematch
        cur, hops = path, 0                 # cur: the file the walk reads (path, or the file a rename brought it from)
        graph, name, steps, out = history_graph(head, cur), func, [], None
        c = next(iter(graph), None)
        while c is not None:
            text_c = show_file(c, cur)
            d = definition(text_c, name)
            if d is None:
                break
            if is_ancestor(c, base):
                out = (name, list(d[0]), steps)
                self._base_paths[(path, func, head, base)] = cur
                break
            if c not in graph:      # unreachable for a closed history_graph: never read as "no proof"
                raise ProvenanceError(f"rename walk: {c[:12]} is not in the history of {cur}")
            parents, subject = graph[c]
            chosen = None
            for q in parents:
                old_text = show_file(q, cur)
                pred = fakematch.predecessor(name, text_c, old_text)
                if pred is None:
                    continue
                if pred[0] == name and pred[1] == d[0]:
                    chosen = (q, pred, old_text)
                    break
                chosen = chosen or (q, pred, old_text)
            if chosen is None:
                moved = self.renamed_from(c, cur) if hops < RENAME_HOPS else None
                if moved is None:
                    break               # created in this file after `base`, or moved in other than by one file rename
                q, old_path = moved
                # the rename record names old_path at q: a git failure reading it, or no history of it, is an error (fail closed)
                old_text = git_text("show", f"{q}:{old_path}")
                pred = fakematch.predecessor(name, text_c, old_text)
                if pred is None or pred[0] != name or pred[1] != d[0]:
                    break               # the rename also changed the function (or it is not there): no proof crosses it
                hops, cur = hops + 1, old_path
                graph = history_graph(q, cur)
                if not graph:
                    raise ProvenanceError(f"rename walk: no history of {old_path} at {q[:12]} (git log printed nothing)")
                c = next(iter(graph))
                continue
            if chosen[1][1] is None:
                break                   # INCLUDE_ASM before
            q, (old, old_def, _), old_text = chosen
            if old_def != d[0] or old != name:
                steps.append((c, q, subject, old, name, list(old_def), list(d[0]), old_text, text_c))
                if cur != path:
                    self._step_paths[(path, c, q)] = cur
            name, c = old, q
        return out

    def renamed_from(self, commit, path):
        """(parent, old path) when `commit` (one parent only) brought `path` in by git's rename detection from exactly one other C
        file of the same link scope (`fakematch.scope_of`), else None: a merge, a root commit, an add, a copy, several sources
        end the walk, so the finding counts. A failed git command or a record outside the accepted forms (`parents_of`,
        `parse_name_status`) raises ProvenanceError (m7-filenames1fix1: fail closed, never a fallback to the old path)."""
        import fakematch
        if not SHA_RE.fullmatch(commit or ""):
            raise ProvenanceError(f"rename walk: {commit!r} is not a full commit sha")
        parents = parents_of(commit)
        if len(parents) != 1:
            return None
        olds = []
        for ln in git_out("diff", "--name-status", "-M", "--diff-filter=R", parents[0], commit, "--", *fakematch.SOURCE_DIRS):
            status, _score, old, new = parse_name_status(ln)
            if status == "R" and new == path:
                olds.append(old)
        if len(olds) != 1 or not olds[0].endswith(".c") or fakematch.scope_of(olds[0]) != fakematch.scope_of(path):
            return None
        return parents[0], olds[0]

    def step_path(self, path, step):
        """The file a `walk` step of `path` read: `path`, or the earlier name of a renamed file (m7-filenames1)."""
        return self._step_paths.get((path, step[0], step[1]), path)

    def base_path(self, path, func, head, base):
        """The file `walk(path, func, head, base)` reached `base` in: `path`, or its earlier name (m7-filenames1)."""
        return self._base_paths.get((path, func, head, base), path)

    def step_map(self, path, base, step):
        """The rename map of one step of `walk` when fakematch proves it rename-only, else None. The proof is fakematch's own,
        `body_change`, whole (the 11-19 rulings; m7-lintbase1fix #1): the shared-header member rename proof (PS1 and PC preprocessed
        units), or a `[sym]` commit's default-name renames with their scoped symbol rows, a map that touches a member, tag or typedef
        name refused (`sym_shared_names`), and no refused own, callee or global rename; or fakematch's macro expansion swap (an
        expression replaced by a macro call with identical PS1 and PC preprocessed tokens; DE2ACC-Q1 (a)), an empty map. A PC macro
        swap is no rename; a give-back to a
        default spelling other than the function's own is not accepted here (it is a rename only as the second half of a pair the
        history walk would have to see: promotion_finding); `proof` accepts it only as the exact undo of the newest kept proved
        rename (GB-Q1, user 2026-11-30), else it counts again. Returns {old: new}; a pad collapse's key is `x[0]`."""
        import fakematch
        c, q, subject, old, name, old_def, new_def, old_text, new_text = step
        key = (path, c, q, old, name)
        if key in self._steps:
            return self._steps[key]
        spath = self.step_path(path, step)
        with _InRoot(self.root):
            renames, rewrite, _hint, refused, own, _ = fakematch.body_change(subject, old_def, new_def, old_text, new_text, spath,
                                                                            spath, q, c, old, name, base)
        m = None
        if refused:
            pass
        elif rewrite is not None:
            if (rewrite[2].startswith(f"shared-header rename at {c[:12]}:") and list(rewrite[0]) == old_def
                    and list(rewrite[1]) == new_def and old == name):
                m = {(a + "[0]" if collapse else a): b for _, _, a, b, _, collapse in fakematch.body_rename_edits(old_def, new_def)}
            elif (rewrite[2].startswith(f"macro expansion swap at {c[:12]}:") and list(rewrite[0]) == old_def
                    and list(rewrite[1]) == new_def and old == name):
                # DE2ACC-Q1 (a), user 2026-12-07 (m7-macroproof1): fakematch's macro expansion swap proof (identical PS1 and PC
                # preprocessed tokens) renames nothing, so the baselined findings keep their text: an empty map. The step is
                # remembered: an entry carried across it whose finding the swap removed is reported stale (`stale`; m7-macroproof1fix1)
                m = {}
                self._swaps.add(key)
        elif renames and not any(fakematch.DEFAULT_NAME_RE.match(b) and (a, b) != own for a, b in renames.items()):
            mapped = [(k, renames.get(t, t) if k == "id" else t) for k, t in old_def]
            if mapped == new_def and (old == name or renames.get(old) == name):
                m = dict(renames)
        self._steps[key] = m
        return m

    def proof(self, e, path, func, head_text, head_rev):
        """([M of each step, oldest first], first line at HEAD, {the steps' commits}): `_proof` without its swap flag."""
        got = self._proof(e, path, func, head_text, head_rev)
        return got and got[:3]

    def _proof(self, e, path, func, head_text, head_rev):
        """([M of each step, oldest first], first line at HEAD, {the steps' commits}, whether a kept step is a proved macro expansion
        swap) when `func`'s definition in `head_text` is the entry's BASE body reached through steps each proved rename-only (`step_map`), else None. With no `head_rev` (a working tree)
        the definition must be the checkout HEAD's, followed from there; during a staged merge (`git merge --no-commit`, MERGE_HEAD
        set) a definition that is not HEAD's must be MERGE_HEAD's exactly, followed from MERGE_HEAD (`working_rev`)."""
        import fakematch
        codec = CODEC.get(e["tool"], "utf-8")
        early = self.show(e["base"], e["file"], codec)
        if early is not None:           # the file has this name at the base: its body must be the entry's (the cheap reject)
            old = definition(early, e["function"])
            if old is None or fakematch.compared_sha256(old[0]) != e["body_sha256"]:
                return None
        new = definition(head_text, func)
        if new is None:
            return None
        head = self.resolve(head_rev) if head_rev else self.working_rev(path, func, new[0], codec)
        if head is None:
            return None
        walk = self.walk(path, func, head, e["base"])
        if walk is None:
            return None
        # the entry's file at its base, under the name it had there (m7-filenames1: a renamed file's row names the new path)
        base_file = e["file"]
        if os.path.normpath(base_file) == os.path.normpath(path):
            base_file = self.base_path(path, func, head, e["base"])
        base_text = self.show(e["base"], base_file, codec)
        old = definition(base_text, e["function"])
        if old is None or fakematch.compared_sha256(old[0]) != e["body_sha256"]:
            return None
        name, at_base, steps = walk
        if name != e["function"] or at_base != list(old[0]):
            return None
        tip = steps[0][6] if steps else at_base
        if tip != list(new[0]):
            return None             # the text checked is not the walk's (a working-tree edit, or another decoding)
        kept = []                   # (step, map) of the proved steps not undone by a later give-back, oldest first
        for step in reversed(steps):
            m = self.step_map(path, e["base"], step)
            if m is None:
                # GB-Q1 (user 2026-11-30, option (a)): a give-back that step_map refuses is still proved when it exactly undoes the
                # newest proved rename still kept: its old definition and name are that rename's new ones, and its new definition
                # and name are that rename's old ones (a net-zero pair). Both steps then drop out, their maps compose to nothing. A
                # lone give-back, a partial undo (another target, other tokens) or an undone unproved edit still counts again
                # (m7-lintbase1fix #1).
                if not (kept and kept[-1][1] and undoes(step, kept[-1][0])):
                    return None
                kept.pop()
                continue
            kept.append((step, m))
        swapped = any((path, s[0], s[1], s[3], s[4]) in self._swaps for s, _ in kept)
        return [m for _, m in kept], new[1], {s[0] for s in steps}, swapped

    def match(self, tool, rule, path, func, text, head_text, head_rev, commits=None):
        """The id of the baseline entry that takes this finding (`text` as the tool prints it, with its absolute line numbers), or
        None. `head_text` is `path` at `head_rev` (None: the working tree, which must hold the checkout HEAD's definition, or in a
        staged merge MERGE_HEAD's: `working_rev`). For fakematch history, `commits` are the walk's causal commits at HEAD: they must
        be the entry's exactly, plus only commits of steps `proof` proved rename-only (the exact history key; m7-lintbase1fix #2)."""
        path = os.path.normpath(path)
        cands = [e for e in self.entries() if e["tool"] == tool and e["rule"] == rule and os.path.normpath(e["file"]) == path]
        got = self._take(cands, tool, rule, path, func, text, head_text, head_rev, commits)
        if got is None and self.range_base is not None and head_rev:
            got = self._take(self.range_base.entries(self, tool, rule, path, func, head_rev), tool, rule, path, func, text,
                             head_text, head_rev, commits)
            if got is not None:
                self.inherited += 1
        return got

    def _take(self, cands, tool, rule, path, func, text, head_text, head_rev, commits):
        """`match` over the entries `cands`: the id of the first one the shared proof carries to this finding, or None."""
        for e in cands:
            got = self.proof(e, path, func, head_text, head_rev)
            if got is None:
                continue
            maps, start, proved = got
            want = e["text"]
            for m in maps:
                want = renamed_text(want, m)
            history = tool == "fakematch" and rule == "fakematch history"
            if "marker" in e and (head_text is None or _renamed_marker(e["marker"], maps) != _base_marker(head_text, func)):
                continue        # m7-lintrename1: a range-base finding of fakematch carries only onto the same marker (renamed)
            have = norm_text(text, start)
            if want != have and not (history and hints_carried(e["text"], maps, have, proved)) \
                    and not (maps and clipped_equal(want, have, QUOTE_WIDTH.get(tool))):
                continue
            if history:
                walk, was = set(commits or ()), set(e["commits"].split())
                if not was <= walk or not walk - was <= proved:
                    continue
            self.skipped += 1
            self.taken.add(e["id"])
            return e["id"]
        return None

    def stale(self, tool, path, head_text, head_rev, findings):
        """[(entry, function at HEAD)] of `tool`'s entries for `path` that no `match` of this run took although `proof` carries them to
        `head_rev` (under the function's current name, `current_names`: the baseline name, or its proved new name) across a proved macro expansion swap, and whose finding the function no longer
        has: the swap removed it (DE2ACC-Q1 (a); m7-macroproof1fix1, macroproof1 review P2 #1). `findings(func)` is every (rule, text)
        the tool gives `func` (the current name) at `head_rev` with no range filtering (a range drops inherited hits before `match` sees them: such an
        entry is still live, never stale). The same shared proof as `match`; a lint prints each as `BASELINE STALE (<id>): ...` and
        does not count it (the entry skips nothing; `--baseline REV --write` drops it)."""
        path, out = os.path.normpath(path), []
        for e in self.entries():
            if e["tool"] != tool or os.path.normpath(e["file"]) != path or e["id"] in self.taken:
                continue
            for func in self.current_names(e, path, head_text, head_rev):
                got = self._proof(e, path, func, head_text, head_rev)
                if got is None:
                    continue
                if got[3]:
                    maps, start, _, _ = got
                    want = e["text"]
                    for m in maps:
                        want = renamed_text(want, m)
                    if not any(rule == e["rule"] and norm_text(text, start) == want for rule, text in findings(func)):
                        out.append((e, func))
                break
        return out

    def current_names(self, e, path, head_text, head_rev):
        """The names at HEAD (`head_text` at `head_rev`) that `stale` hands the shared proof for entry `e`, in order: the baseline
        name when `head_text` still defines it, else every function `head_text` defines whose history walk (`walk`, the one `_proof`
        follows) reaches `e`'s base under the baseline name: the function's current name after a proved rename (m7-macroproof1fix2,
        macroproof1fix1 review P2 #1). Only a filter: `_proof` alone decides whether the entry is carried."""
        import fakematch
        if definition(head_text, e["function"]) is not None:
            return [e["function"]]
        codec, out = CODEC.get(e["tool"], "utf-8"), []
        for func in sorted(fakematch.definitions(head_text or "")):
            new = definition(head_text, func)
            if new is None:
                continue
            head = self.resolve(head_rev) if head_rev else self.working_rev(path, func, new[0], codec)
            walk = head and self.walk(path, func, head, e["base"])
            if walk and walk[0] == e["function"]:
                out.append(func)
        return out


# The git revision forms a range base may be given as (m7-lintrename1fix1, review P2 of m7-lintrename1; gitrevisions(7)), checked
# BEFORE git sees the text: a <sha1> (full or abbreviated, 4-40 hex digits), a <refname> (HEAD, a branch or tag name, refs/...
# paths), then any run of the ancestry suffixes <rev>~[<n>] and parent suffixes <rev>^[<n>]. Every other form is refused with a
# named LoadError, never handed to git: a reflog selector (<refname>@{<n>}, @{-<n>}, @{upstream}, any `@{`), an explicit
# peel (<rev>^{<type>}, <rev>^{}, <rev>^{/<text>}), a path (<rev>:<path>), a message search (:/<text>), a range (`..`, `...`, a
# `^<rev>` exclusion), an empty text and anything else. A refname here is the conservative subset of git-check-ref-format(1):
# components of [A-Za-z0-9_.-] (no leading `.` or `-`, no `..`, no `.lock` end) joined by single `/`; a name with other
# characters (an `@` included) is refused although git might accept it (fail closed).
_REV_SHA = r"[0-9a-f]{4,40}"
_REV_COMPONENT = r"(?!\.)(?!-)[A-Za-z0-9_.-]+(?<!\.lock)"
_REV_REFNAME = rf"{_REV_COMPONENT}(?:/{_REV_COMPONENT})*"
_REV_SUFFIX = r"(?:~[0-9]*|\^[0-9]*)"
REVISION_RE = re.compile(rf"(?:{_REV_SHA}|{_REV_REFNAME}){_REV_SUFFIX}*")


def revision_syntax(rev):
    """Raise LoadError naming the refused family unless `rev` is one of REVISION_RE's accepted forms (see above)."""
    if not isinstance(rev, str) or not rev:
        raise LoadError(f"range base {rev!r}: empty revision (unsupported revision syntax)")
    if "@{" in rev:
        raise LoadError(f"range base {rev}: reflog selector `@{{...}}` refused (unsupported revision syntax)")
    if "^{" in rev:
        raise LoadError(f"range base {rev}: explicit peeling `^{{...}}` refused (unsupported revision syntax)")
    if ":" in rev:
        raise LoadError(f"range base {rev}: a path or message search (`:`) refused (unsupported revision syntax)")
    if ".." in rev or rev.startswith("^"):
        raise LoadError(f"range base {rev}: a revision range or exclusion refused (unsupported revision syntax)")
    if not REVISION_RE.fullmatch(rev):
        raise LoadError(f"range base {rev}: unsupported revision syntax (a sha, a refname, then ~N/^N suffixes only)")


class RangeBase:
    """The findings a range lint's comparison base already had (m7-lintrename1): `Baseline.match`'s second source, after the
    baseline files. A finding at HEAD on a function whose history walk reaches the range base `sha` is inherited when the same tool
    gave that function there the same rule and text (its lines counted from the definition) and the shared proof (`_proof`: each
    step after the base proved rename-only by fakematch's own `body_change`) carries the base body to HEAD's, the text renamed by the
    proved maps; for fakematch history, the base finding's causal commits plus only proved steps (as for a baseline entry). So a
    pure rename (a [sym] commit, a shared-header member rename, a proved macro swap) or a comment-only edit in the range never
    re-reports a finding the base had, and nothing else is carried: an edit the proof refuses, another text, another rule or a
    function the walk does not follow to the base still counts (fail closed).

    The base findings are each tool's own, at the base revision with the base's own `include/` (`git archive BASE include`):
    devicelint `lint_source(None, text)` (every function), extentlint `lint("", text)` keyed by `hit_function`, fakematch history
    `body_findings(..., BASE, base=BASE)` and ps1-split `split_sites`' byte-offset casts. Every failure to read the base (a git
    command that fails, an archive that does not extract, a lint that raises) is a LoadError: the range lint stops with exit 2, it
    never reads it as "no finding at the base"."""

    def __init__(self, root, rev):
        self.root = root
        revision_syntax(rev)
        sha = (_git(root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}") or "").strip()
        if not re.fullmatch(r"[0-9a-f]{40}", sha):
            raise LoadError(f"range base {rev}: not a commit")
        self.sha, self._tmp, self._found = sha, None, {}

    def close(self):
        import shutil
        if self._tmp:
            shutil.rmtree(self._tmp, ignore_errors=True)
            self._tmp = None

    def include(self):
        """The directory holding the base's `include/` (extracted once); a failed extraction is a LoadError."""
        import subprocess
        import tempfile
        if self._tmp is None:
            tmp = tempfile.mkdtemp(prefix="rangebase-")
            # a base whose tree has no `include` entry at all (git ls-tree exits 0 and lists nothing) lints with an empty include/,
            # as the head side does when its own archive has none; a failed ls-tree is a LoadError, never "no headers"
            listed = subprocess.run(["git", "ls-tree", "--name-only", self.sha, "--", "include"], cwd=self.root,
                                    capture_output=True)
            try:
                if listed.returncode:
                    raise LoadError(f"git ls-tree {self.sha[:12]} include: "
                                    f"{listed.stderr.decode(errors='replace').strip()}")
                if listed.stdout.strip():
                    _include(self.root, self.sha, tmp)
                else:
                    os.mkdir(os.path.join(tmp, "include"))
            except (LoadError, OSError, subprocess.CalledProcessError) as e:
                import shutil
                shutil.rmtree(tmp, ignore_errors=True)
                raise LoadError(f"range base {self.sha[:12]}: {e}")
            if not os.path.isdir(os.path.join(tmp, "include")):
                import shutil
                shutil.rmtree(tmp, ignore_errors=True)
                raise LoadError(f"range base {self.sha[:12]}: git archive gave no include/")
            self._tmp = tmp
            import atexit
            atexit.register(self.close)     # every exit path of the range lint, the early `return 2`s included
        return self._tmp

    def text(self, path, codec="utf-8"):
        out = _git(self.root, "show", f"{self.sha}:{path}", codec=codec)
        if out is None:
            raise LoadError(f"range base {self.sha[:12]}: git show {path} failed")
        return out

    def findings(self, tool, path, func, renames=None):
        """[(rule, text as the tool prints it, causal commits or None)] `tool` gives `func` of `path` at the base. With `renames`
        ({old address name: new name}; devicelint and extentlint only) the base text is linted with those names replaced first
        (`renamed_text`, the whole file): `func` is then the function's renamed name."""
        if tool not in ("devicelint", "extentlint", "fakematch"):
            raise LoadError(f"range base {self.sha[:12]}: no base findings for {tool}")
        if renames and tool == "fakematch":
            raise LoadError(f"range base {self.sha[:12]}: no renamed base findings for {tool}")
        key = (tool, path, func) if tool == "fakematch" else (tool, path)
        if renames:
            key += (tuple(sorted(renames.items())),)   # m7-lintrename1: the renamed base is its own verdict (identity: the map)
        if key not in self._found:
            try:
                self._found[key] = getattr(self, "_" + tool)(path, func, renames) if renames else \
                    getattr(self, "_" + tool)(path, func)
            except LoadError:
                raise
            except Exception as e:          # a lint that raises on the base text: no verdict, never "no finding"
                raise LoadError(f"range base {self.sha[:12]}: {tool} on {path}: {type(e).__name__}: {e}")
        got = self._found[key]
        return got if tool == "fakematch" else got.get(func, [])

    def _devicelint(self, path, func, renames=None):
        import devicelint
        text, out = self.text(path, "latin-1"), {}
        text = renamed_text(text, renames) if renames else text
        for _line, f, rid, msg in devicelint.lint_source(None, text, os.path.join(self.include(), "include"), path=path):
            out.setdefault(f, []).append((f"{rid} {devicelint.RULE[rid][1]}", msg, None))
        return out

    def _extentlint(self, path, func, renames=None):
        import extentlint
        text, out = self.text(path), {}
        text = renamed_text(text, renames) if renames else text
        overlay = not (path.startswith("src/") and not path.startswith("src/ovl/"))
        with extentlint.at_root(self.include()):
            hits = extentlint.lint("", text, overlay=overlay, path=path)
        for h in hits:
            f = extentlint.hit_function(text, h)
            if f:
                out.setdefault(f, []).append(("LINT", h, None))
        return out

    def _fakematch(self, path, func):
        import devicelint
        import fakematch
        text, out = self.text(path), []
        funcs = fakematch.marked(text)
        if func not in funcs:
            return out
        with _InRoot(self.root):
            if fakematch.SPLIT in funcs[func]:
                sites = devicelint.split_sites(text, {func}, os.path.join(self.include(), "include")).get(func, [])
                out += [("ps1-split", f"FAKEMATCH({fakematch.SPLIT}) {msg}: `{site}`", None)
                        for _line, site, msg in sites if msg.startswith("pointer cast over a byte offset")]
            trace = {}
            for msg in fakematch.body_findings(path, func, text, self.sha, notices=[], base=self.sha, trace=trace):
                out.append(("fakematch history", msg, trace.get("commits")))
        return out

    def entries(self, baseline, tool, rule, path, func, head_rev):
        """Baseline-shaped entries (id `range-base@<sha12>`) of the base findings of the function `func` at `head_rev` comes from:
        its name where `baseline.walk` reaches the base. [] when the walk does not reach it (created, moved in, or INCLUDE_ASM in
        the range: such a function's findings are new)."""
        head = baseline.resolve(head_rev)
        walk = head and baseline.walk(path, func, head, self.sha)
        if not walk:
            return []
        name, codec, out = walk[0], CODEC.get(tool, "utf-8"), []
        bpath = baseline.base_path(path, func, head, self.sha)     # the file's name at the base (m7-filenames1: a rename)
        base_text = self.text(bpath, codec)
        found = list(self.findings(tool, bpath, name))
        renames = None if tool == "fakematch" else address_renames(baseline, path, self.sha, walk[2])
        if renames:
            # m7-lintrename1 (class (a)): a lint that keys on a global's name (extentlint 4b on `Player_work`) judges a [sym]-renamed
            # global by its new name only, so the base text, still spelling `D_800B51B0`, gives it no finding there. The base is
            # also linted with the walk's proved address-name renames applied (the base file's own text and headers otherwise):
            # its findings are the base's under the head's names. `_take` still carries one only through the shared proof.
            seen = {t for _, t, _ in found}
            found += [f for f in self.findings(tool, bpath, renames.get(name, name), renames) if f[1] not in seen]
        for r, t, commits in found:
            if r != rule:
                continue
            e = _entry(tool, r, path, name, t, self.sha, base_text, commits)
            if e is not None:
                e["id"] = f"range-base@{self.sha[:12]}"
                if tool == "fakematch":
                    # the marker is part of what fakematch judges (body_changed): a range that edits it (an `edited body`
                    # modifier added, another class, another note) re-judges the function, so the base finding is not carried
                    e["marker"] = _base_marker(base_text, name)
                out.append(e)
        return out


def address_renames(baseline, path, base, steps):
    """{address name at the base: its name at HEAD} of the global renames (`func_XXXXXXXX`, `D_XXXXXXXX`: fakematch.ADDRESS_NAME_RE)
    in the maps of `steps` (a `Baseline.walk`'s, newest first), composed oldest first; {} when a step is not proved rename-only
    (`step_map` None: `_proof` refuses the walk anyway) or no address name is renamed. Local, member and pad-collapse keys are left
    out: only a file-scope global's rename is applied to the whole base file."""
    import fakematch
    out = {}
    for step in reversed(steps):
        m = baseline.step_map(path, base, step)
        if m is None:
            return {}
        out = {a: m.get(b, b) for a, b in out.items()}
        for a, b in m.items():
            if fakematch.ADDRESS_NAME_RE.match(a) and a not in out and a not in out.values():
                out[a] = b
    return {a: b for a, b in out.items() if a != b}


def _base_marker(text, func):
    """[(classes, note)] of the FAKEMATCH markers above `func` in a file's text (fakematch._markers, the `edited body` modifier
    included): what RangeBase keeps of the base so `_take` can compare it with the head's."""
    import fakematch
    return [(list(m[2]), m[3]) for m in fakematch._markers(text) if m[1] == func]


def _renamed_marker(marker, maps):
    """A `_base_marker` list with each note renamed by the proved `maps` in order (renamed_text; the classes stay as they are)."""
    out = []
    for classes, note in marker:
        for m in maps:
            note = renamed_text(note, m)
        out.append((classes, note))
    return out


SKIPPED_NOTE_FORMAT = ", {count} baseline finding(s) skipped"
# Non-capturing count: summary readers keep the actual finding count in group 1.
SKIPPED_NOTE_RE = (re.escape(SKIPPED_NOTE_FORMAT).replace(re.escape("{count}"), r"\d+")
                   + r"(?: \(\d+ of them inherited from the range base\))?")        # inherited_note (m7-lintrename1)


def undoes(later, earlier):
    """True when `walk` step `later` exactly undoes step `earlier` (GB-Q1, user 2026-11-30): the definition tokens and the function
    name before `earlier` are the ones after `later`, and the ones after `earlier` are the ones before `later`."""
    return (list(later[5]) == list(earlier[6]) and list(later[6]) == list(earlier[5])
            and later[3] == earlier[4] and later[4] == earlier[3])


def skipped_note(n):
    return SKIPPED_NOTE_FORMAT.format(count=n)


def inherited_note(baseline):
    """The summary's note of how many of the skipped findings the range base carried (RangeBase), or "" for none."""
    n = getattr(baseline, "inherited", 0) if baseline is not None else 0
    return f" ({n} of them inherited from the range base)" if n else ""


def stale_line(e):
    """The line a lint prints for an entry `Baseline.stale` found (not a finding: it is not counted)."""
    return (f"BASELINE STALE ({e['id']}): {e['file']}: {e['function']}: [{e['rule']}] {e['text']} (a proved macro expansion swap "
            f"removed this finding: the entry is stale; `tools/lint_accepted.py --baseline REV --tool {e['tool']} --write` drops it)")


# --- the generator (`--baseline REV`) ----------------------------------------------------------------------------------------------

# The header names the revision it was generated at (`{base}`, the full sha `--baseline REV` resolved), never the branch: a
# lane merge commit or an integration-branch revision reads the same (namerekey1 review P3, m7-lintsweep1).
BASELINE_HEADER = (
    "# The lint baseline (user 2026-11-26 \"Baseline them\"; m7-lintbase1; tools/lint_accepted.py, \"the baseline\"): every finding {tool}\n"
    "# reported at {base} that no hand entry of config/lint_accepted.yaml takes, one entry each, for the functions of\n"
    "# {scope}. A range check skips such a finding only on a body that is the one hashed here or a proven rename of it (a commit\n"
    "# that also builds byte-identical); a changed body or text counts again. Generated: do not edit by hand;\n"
    "# `.venv/bin/python tools/lint_accepted.py --baseline {base} --tool {tool} --write` rewrites it, `--check` compares it.\n")


def _entry(tool, rule, path, func, text, base, text_at, commits=None, codec="utf-8"):
    """The baseline entry of one finding (`text` as printed, absolute lines) of `func` in `path` whose text at `base` is `text_at`."""
    import fakematch
    d = definition(text_at, func)
    if d is None:
        return None
    e = {"kind": "baseline", "tool": tool, "rule": rule, "file": path, "function": func, "text": norm_text(text, d[1]),
         "body_sha256": fakematch.compared_sha256(d[0]), "base": base, "ruling": BASELINE_RULING}
    if tool == "fakematch":
        e["commits"] = " ".join(commits) if commits else "-"
    return e


def _files(root, rev, dirs, suffix=".c"):
    out = _git(root, "ls-tree", "-r", "--name-only", rev, "--", *dirs) or ""
    return sorted(p for p in out.split("\n") if p.endswith(suffix))


def _include(root, rev, tmp):
    import subprocess
    tar = subprocess.run(["git", "archive", rev, "include"], cwd=root, capture_output=True)
    if tar.returncode:
        raise LoadError(f"git archive {rev} include: {tar.stderr.decode(errors='replace').strip()}")
    subprocess.run(["tar", "-x", "-C", tmp], input=tar.stdout, check=True)
    return os.path.join(tmp, "include")


def gen_devicelint(root, rev, tmp, accepted, skipped):
    import devicelint
    inc, out = _include(root, rev, tmp), []
    for p in _files(root, rev, ("src/main", "src/ovl", "src/logo")):
        text = _git(root, "show", f"{rev}:{p}", codec="latin-1")
        for line, func, rid, msg in devicelint.lint_source(None, text, inc, path=p):
            rule = f"{rid} {devicelint.RULE[rid][1]}"
            if accepted.device(p, func, rule, msg, text):
                continue
            e = _entry("devicelint", rule, p, func, msg, rev, text) if func != "(file)" else None
            if e is None:
                skipped.append(f"devicelint {p}:{line}: {func}: [{rule}] (no function to key it on)")
                continue
            out.append(e)
    return out


def gen_extentlint(root, rev, tmp, accepted, skipped, rekey=None):
    import extentlint
    extentlint.ROOT_OVERRIDE = os.path.dirname(_include(root, rev, tmp))
    out, hits = [], []
    try:
        for p in _files(root, rev, ("src",)):
            text = _git(root, "show", f"{rev}:{p}", codec="utf-8")
            overlay = not (p.startswith("src/") and not p.startswith("src/ovl/"))
            for h in extentlint.lint("", text, overlay=overlay, path=p):
                func = extentlint.hit_function(text, h)
                e = _entry("extentlint", "LINT", p, func, h, rev, text) if func else None
                if e is None:
                    skipped.append(f"extentlint {p}: {h[:100]} (a file-level hit: no function to key it on)")
                    continue
                hits.append((p, func, h, text, e))
    finally:
        extentlint.ROOT_OVERRIDE = None
    if rekey is None:
        return [e for *_, e in hits]
    for p, func, h, text, e, how in rekey.carry("extentlint", "LINT", rev, hits):
        if how is None:
            skipped.append(f"extentlint {p}: {func}: {h[:100]} (--rekey: no row of the current census carries it to {rev[:10]})")
            continue
        out.append(e)
    return out


class Rekey:
    """`--baseline REV --rekey` (m7-exrekey1, EX-Q1 (a)): re-key a census to REV without adding a finding. A finding at REV keeps
    its row only when a row of the current census (config/lint_baseline/) carries it there: `same` (the row's body hash, function
    and text unchanged), `rename` (`Baseline.match` at REV: the shared rename proof), or `moved` (the history walk fails, e.g.
    the function moved to another file, but an unused row of the same tool and rule names the same function with the same text
    and the same body hash). Anything else (a new finding, or an old one on a body edited since) stays out and is listed."""

    def __init__(self, root, census_rev=None):
        """`census_rev` (`--rekey-from REV`; m7-exrekey1fix1, exrekey1 review P2 #1): the proof input is the census as committed at
        REV (its `config/lint_baseline/<tool>.*.yaml`, split files apart), not the working tree's, so a census already re-keyed
        once can be re-keyed again from the original rows. A REV that is no commit, or holds no extentlint census, is a LoadError."""
        import tempfile
        self.census_rev, self._tmp = None, None
        if census_rev is None:
            self.base = Baseline(root)
        else:
            sha = (_git(root, "rev-parse", "--verify", "--quiet", f"{census_rev}^{{commit}}") or "").strip()
            if not sha:
                raise LoadError(f"--rekey-from {census_rev}: not a commit")
            names = [n for n in (_git(root, "ls-tree", "--name-only", f"{sha}:{BASELINE_DIR}") or "").split()
                     if n.startswith("extentlint.") and n.endswith(".yaml") and not n.endswith(".split.yaml")]
            if not names:
                raise LoadError(f"--rekey-from {census_rev}: no extentlint census under {BASELINE_DIR} there")
            self._tmp = tempfile.mkdtemp(prefix="rekey-census-")
            for n in names:
                with open(os.path.join(self._tmp, n), "w", encoding="utf-8") as fh:
                    fh.write(_git(root, "show", f"{sha}:{BASELINE_DIR}/{n}", codec="utf-8"))
            self.census_rev, self.base = sha, Baseline(root, directory=self._tmp)
        self.counts, self.rows = {}, []

    def close(self):
        import shutil
        if self._tmp:
            shutil.rmtree(self._tmp, ignore_errors=True)
            self._tmp = None

    def carry(self, tool, rule, rev, hits):
        """[(path, func, hit, text, new entry, how)] for `hits` [(path, func, hit as printed, text at rev, new entry)];
        `how` is "same", "rename", "moved" or None. Two passes: every proof first, then the moved rows among the unused ones."""
        olds = {e["id"]: e for e in self.base.entries() if e["tool"] == tool and e["rule"] == rule}
        used, got = set(), []
        for p, func, h, text, e in hits:
            bid = self.base.match(tool, rule, p, func, h, text, rev)
            how = None
            if bid and bid not in used:
                o = olds[bid]
                same = (o["file"], o["function"], o["text"], o["body_sha256"]) == (p, func, e["text"], e["body_sha256"])
                how = "same" if same else "rename"
                used.add(bid)
            got.append([p, func, h, text, e, how, bid if how else None])
        for g in got:
            if g[5] is not None:
                continue
            e = g[4]
            o = next((o for i, o in sorted(olds.items()) if i not in used and o["function"] == e["function"]
                      and o["text"] == e["text"] and o["body_sha256"] == e["body_sha256"]), None)
            if o is not None:
                g[5], g[6] = "moved", o["id"]
                used.add(o["id"])
        for g in got:
            self.counts[g[5] or "left out"] = self.counts.get(g[5] or "left out", 0) + 1
            self.rows.append((g[6], g[0], g[1], g[5]))
        self.counts["vanished"] = len(set(olds) - used)
        self.vanished = sorted(set(olds) - used)
        return [tuple(g[:6]) for g in got]


def gen_fakematch(root, rev, tmp, accepted, skipped, split_only=False):
    import fakematch
    import devicelint
    out = []
    for hit in (_git(root, "grep", "-l", "FAKEMATCH(", rev, "--", *fakematch.SOURCE_DIRS) or "").split():
        p = os.path.normpath(hit.split(":", 1)[1])
        if not p.endswith(".c"):
            continue
        text = fakematch.git_show(rev, p) or ""
        split = {f for f, classes in fakematch.marked(text).items() if fakematch.SPLIT in classes}
        src = devicelint.Src(text)
        cbl = src.comment_lines()
        for func in sorted(split & src.funcs.keys()) if split_only else ():
            for line, site, msg in devicelint.byte_offset_hits(devicelint.Fn(src, func, cbl)):
                message = f"FAKEMATCH({fakematch.SPLIT}) {msg}: `{site}`"
                out.append(_entry("fakematch", "ps1-split", p, func, message, rev, text))
        if split_only:
            continue
        for func in sorted(fakematch.marked(text)):
            trace = {}
            for msg in fakematch.body_findings(p, func, text, rev, notices=[], base=rev, trace=trace):
                if accepted.history(p, func, msg, trace):
                    continue
                e = _entry("fakematch", "fakematch history", p, func, msg, rev, text, trace.get("commits"))
                if e is None:
                    skipped.append(f"fakematch {p}: {msg[:100]} (no definition to key it on)")
                    continue
                out.append(e)
    return out


def gen_formlint(root, rev, tmp, accepted, skipped, jobs=4):
    """formlint over every MATCHING function at `rev`. It compiles in `root`'s build (its include/, expected/ objects and
    objdiff.json), so `root` must be a built checkout whose include/ and config/ are `rev`'s; the C text is `rev`'s."""
    import formlint
    import diff
    import m2ctx
    if _git(root, "diff", "--name-only", rev, "--", "include", "config/compilers.yaml", "config/units.us.yaml"):
        raise LoadError(f"formlint: the checkout's include/ or compiler config is not {rev}'s: run it in a built checkout of {rev}")
    from pathlib import Path
    units = {u["source"]: u for u in diff.load_units(Path(root)) if u["source"]}
    jlist = []
    for p in _files(root, rev, ("src/main", "src/ovl", "src/logo")):
        if p not in units:
            continue
        text = _git(root, "show", f"{rev}:{p}", codec="utf-8")
        comp = m2ctx.unit_compiler(units[p]["name"], source=p)
        for func in formlint.devicelint.Src(text).funcs:
            jlist.append(formlint.prepare_job(Path(root), units[p], func, text=text, comp=comp))
    formlint.run_jobs(Path(root), jlist, jobs)
    out = []
    for job in jlist:
        if job.note or job.error:
            if job.error:
                skipped.append(f"formlint {job.unit['source']}: {job.func}: {job.note or 'error'}")
            continue
        for v, res in job.results:
            need = v.gate
            if res["status"] == "match" and need:
                rule, text = "PLAIN MATCHES", f"{v.desc}: apply it"
            elif res["status"] == "needed" and need and not job.src.comment_near(v.lines or [job.src.line_of(v.pos)]):
                detail = f"{res['lines']} differing line{'s' if res['lines'] != 1 else ''}"
                if res.get("data"):
                    detail = f"changes data outside the function ({res['data']})"
                if res["size"]:
                    detail += f", size {res['size'][0]} -> {res['size'][1]} B"
                rule, text = "NEEDED without a comment", f"{v.desc}: {detail}"
            else:
                continue
            out.append(_entry("formlint", rule, job.unit["source"], job.func, text, rev, job.src.text))
    return [e for e in out if e]


GENERATORS = {"devicelint": gen_devicelint, "extentlint": gen_extentlint, "fakematch": gen_fakematch, "formlint": gen_formlint}


def baseline_files(entries, rekey=False):
    """{file name: text} of the baseline files for `entries` (one tool): one file per scope, entries sorted, ids numbered.
    `rekey`: the header names the `--rekey` regeneration (a re-keyed census is not the plain generator's output); a census rev
    (str) names `--rekey-from REV` instead (m7-exrekey1fix1)."""
    by = {}
    for e in entries:
        by.setdefault((scope_name(e["file"]), e["rule"] == "ps1-split"), []).append(e)
    out = {}
    for (scope, split), es in sorted(by.items()):
        es.sort(key=lambda e: (e["file"], e["function"], e["rule"], e["text"]))
        tool, lines, seen = es[0]["tool"], [], {}
        header = BASELINE_HEADER.format(tool=tool, base=es[0]["base"], scope=scope.replace(".", " "))
        if split:
            header = header.replace("A range check", "A range or whole-tree check")
            header = header.replace("--tool fakematch --write", "--tool fakematch --split-casts --write")
        if rekey:
            how = f"--rekey-from {rekey}" if isinstance(rekey, str) else "--rekey"     # m7-exrekey1fix1: the census it was proved from
            header = header.replace(f"--tool {tool} --write", f"--tool {tool} {how} --write")
            header = header.replace("that no hand entry of config/lint_accepted.yaml takes", "that the census before it carried there\n# (re-keyed, --rekey: same body, proved rename or moved; m7-exrekey1) and no hand entry of config/lint_accepted.yaml takes")
        lines.append(header)
        for e in es:
            key = f"bl-{tool}-{scope}{'-split' if split else ''}-{e['function']}"
            seen[key] = seen.get(key, 0) + 1
            e = {"id": f"{key}-{seen[key]}", **e}
            for i, k in enumerate(BASELINE_FIELDS + (("commits",) if tool == "fakematch" else ())):
                lines.append(("- " if i == 0 else "  ") + f"{k}: {json.dumps(e[k])}")
        out[f"{tool}.{scope}{'.split' if split else ''}.yaml"] = "\n".join(lines) + "\n"
    return out


def generate(root, rev, tools, jobs=4, split_only=False, rekey=None):
    """({file name: text} for the tools, [findings left out with the reason], {tool: count}). `rekey` (a `Rekey`, extentlint
    only): keep only the findings the current census carries to `rev`."""
    import shutil
    import tempfile
    sha = (_git(root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}") or "").strip()
    if not sha:
        raise LoadError(f"--baseline {rev}: not a commit")
    accepted, files, skipped, counts = Accepted(root=root), {}, [], {}
    for tool in tools:
        tmp = tempfile.mkdtemp(prefix=f"lintbase-{tool}-")
        try:
            gen = GENERATORS[tool]
            if split_only:
                entries = gen_fakematch(root, sha, tmp, accepted, skipped, split_only=True)
            elif rekey is not None:
                entries = gen_extentlint(root, sha, tmp, accepted, skipped, rekey=rekey)
            else:
                entries = gen(root, sha, tmp, accepted, skipped, jobs) if tool == "formlint" else gen(root, sha, tmp, accepted, skipped)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        counts[tool] = len(entries)
        files.update(baseline_files(entries, rekey=(rekey.census_rev or True) if rekey is not None else False))
    return files, skipped, counts


def main(argv):
    import sys
    if len(argv) == 3 and argv[0] == "--body-hash":
        with open(argv[1], encoding="latin-1") as fh:
            d = body_sha256(fh.read(), argv[2])
        if d is None:
            print(f"lint_accepted: no definition of {argv[2]} in {argv[1]}", file=sys.stderr)
            return 2
        print(d)
        return 0
    if len(argv) in (3, 4) and argv[0] == "--history-key":
        body, commits, msgs = history_key(argv[1], argv[2], *argv[3:])
        if body is None:
            print(f"lint_accepted: the history walk of {argv[2]} in {argv[1]} reaches no promotion", file=sys.stderr)
            return 2
        print(f"body_sha256: {json.dumps(body)}\ncommits: {json.dumps(' '.join(commits))}")
        for m in msgs:
            print(f"finding: {m}")
        return 0
    if len(argv) in (3, 4) and argv[0] == "--marker-body-key":
        key = marker_body_key(argv[1], argv[2], *argv[3:])
        if key is None:
            print(f"lint_accepted: no marker/body event for {argv[2]} in {argv[1]} at {argv[3] if len(argv) == 4 else 'HEAD'}",
                  file=sys.stderr)
            return 2
        for field, value in key.items():
            print(f"{field}: {json.dumps(value)}")
        return 0
    if argv == ["--check"]:
        try:
            n = len(Accepted().entries())
            b = len(Baseline().entries())
        except LoadError as e:
            print(f"lint_accepted: {e}", file=sys.stderr)
            return 2
        print(f"lint_accepted: {n} entr{'y' if n == 1 else 'ies'}, {b} baseline entr{'y' if b == 1 else 'ies'}", file=sys.stderr)
        return 0
    if argv[:1] == ["--baseline"] and len(argv) >= 2:
        return baseline_main(argv[1:])
    if argv[:1] == ["--stale"] and len(argv) in (2, 3):
        return stale_main(*argv[1:])
    print("usage: lint_accepted.py --body-hash FILE FUNC | --history-key FILE FUNC [REV] | --marker-body-key FILE FUNC [REV] | --check\n"
          "       lint_accepted.py --baseline REV [--tool TOOL]... [--split-casts | --rekey | --rekey-from CENSUS_REV] [-j N] [--write | --check]\n"
          "       lint_accepted.py --stale BASE [HEAD]", file=sys.stderr)
    return 2


STALE_TOOLS = ("devicelint", "extentlint")


def stale_findings(root, rev, tmp, tool, path, text):
    """The `findings(func)` callback of `Baseline.stale` for `tool` on `path` (`text`, its content at `rev`): every (rule, text) the
    tool gives the function at `rev`, as the baseline generator runs it (no range filter: `gen_devicelint`, `gen_extentlint`)."""
    if tool == "devicelint":
        import devicelint
        inc = os.path.join(tmp, "include")
        return lambda func: [(f"{rid} {devicelint.RULE[rid][1]}", msg) for _, fn, rid, msg in
                             devicelint.lint_source(None, text, inc, only={func}, path=path) if fn == func]
    import extentlint
    overlay = not (path.startswith("src/") and not path.startswith("src/ovl/"))

    def hits(func):
        extentlint.ROOT_OVERRIDE = tmp
        try:
            return [("LINT", h) for h in extentlint.lint("", text, overlay=overlay, path=path) if extentlint.hit_function(text, h) == func]
        finally:
            extentlint.ROOT_OVERRIDE = None
    return hits


def stale_main(base, head="HEAD", root="."):
    """`--stale BASE [HEAD]` (m7-macroproof1fix1, macroproof1 review P2 #1): the baseline entries of devicelint and extentlint for
    the C files BASE..HEAD adds or changes under src/ that the shared proof (`Baseline.proof`, the same as a range check's) carries to
    HEAD across a proved macro expansion swap (DE2ACC-Q1 (a)) although the swap removed their finding: one `BASELINE STALE (<id>):`
    line each (`stale_line`), exit 1 when there is one (drop them with `--baseline REV --write`), 0 when none, 2 on an error. Entries
    carried by renames only, or by no step, are not judged here (`--baseline REV --check` compares the whole census)."""
    import shutil
    import sys
    import tempfile
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    base_sha, head_sha = (_git(root, "rev-parse", "--verify", "--quiet", f"{r}^{{commit}}") for r in (base, head))
    if not base_sha or not head_sha:
        print(f"lint_accepted --stale: no commit {base if not base_sha else head}", file=sys.stderr)
        return 2
    head_sha = head_sha.strip()
    names = (_git(root, "diff", "--no-renames", "--name-only", "--diff-filter=AM", base_sha.strip(), head_sha, "--", "src") or "").split()
    baseline, n, tmp = Baseline(root), 0, tempfile.mkdtemp(prefix="lint-stale-")
    try:
        _include(root, head_sha, tmp)
        for p in sorted(x for x in names if x.endswith(".c")):
            for tool in STALE_TOOLS:
                text = _git(root, "show", f"{head_sha}:{p}", codec=CODEC.get(tool, "utf-8"))
                if text is None:
                    continue
                for e, _ in baseline.stale(tool, p, text, head_sha, stale_findings(root, head_sha, tmp, tool, p, text)):
                    print(stale_line(e))
                    n += 1
    except LoadError as e:
        print(f"lint_accepted --stale: {e}", file=sys.stderr)
        return 2
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"lint_accepted --stale: {n} stale baseline entr{'y' if n == 1 else 'ies'} ({base}..{head}; {', '.join(STALE_TOOLS)})",
          file=sys.stderr)
    return 1 if n else 0


def baseline_main(argv):
    """`--baseline REV [--tool TOOL]... [--split-casts] [-j N] [--write | --check]`: the baseline of REV for the tools (default devicelint, extentlint,
    fakematch; formlint only when named: it compiles every MATCHING function in this checkout's build, which must be REV's).
    `--rekey` with `--tool extentlint` keeps only the findings the current census carries to REV (`Rekey`; m7-exrekey1) and
    lists each finding's class (same, rename, moved, left out) and each vanished row; `--rekey --check` at the census's own base
    is the census unchanged. `--rekey-from CENSUS_REV` is `--rekey` whose proof input is the census committed at CENSUS_REV instead
    of the working tree's (m7-exrekey1fix1: re-key again from the original rows).
    `--split-casts` with `--tool fakematch` generates only split-cast findings, in separate `.split.yaml` files; existing history
    baseline files are preserved. Plain regeneration preserves the separate split census in turn.
    Without `--write` or `--check`, print the counts. `--write`: rewrite the selected baseline files under config/lint_baseline/ (and remove their stale ones);
    `--check`: exit 1 when the files differ from what REV gives."""
    import sys
    rev, rest = argv[0], argv[1:]
    tools, mode, jobs, split_only, rekey = [], None, 4, False, None
    while rest:
        a = rest.pop(0)
        if a == "--tool" and rest and rest[0] in BASELINE_TOOLS:
            tools.append(rest.pop(0))
        elif a == "--split-casts":
            split_only = True
        elif a == "--rekey":
            rekey = rekey or "work"
        elif a == "--rekey-from" and rest:
            rekey = ("from", rest.pop(0))
        elif a == "-j" and rest and rest[0].isdigit():
            jobs = int(rest.pop(0))
        elif a in ("--write", "--check") and mode is None:
            mode = a
        else:
            print(f"lint_accepted --baseline: bad argument {a!r} (tools: {', '.join(BASELINE_TOOLS)})", file=sys.stderr)
            return 2
    tools = tools or [t for t in BASELINE_TOOLS if t != "formlint"]
    if split_only and tools != ["fakematch"]:
        print("lint_accepted --baseline: --split-casts requires --tool fakematch alone", file=sys.stderr)
        return 2
    if rekey is not None and tools != ["extentlint"]:
        print("lint_accepted --baseline: --rekey requires --tool extentlint alone (--rekey-from too)", file=sys.stderr)
        return 2
    try:
        if rekey is not None:
            rekey = Rekey(".", census_rev=rekey[1] if isinstance(rekey, tuple) else None)
        files, left, counts = generate(".", rev, tools, jobs, split_only=split_only, rekey=rekey)
    except LoadError as e:
        print(f"lint_accepted --baseline: {e}", file=sys.stderr)
        return 2
    finally:
        if isinstance(rekey, Rekey):
            rekey.close()
    for line in left:
        print(f"not baselined: {line}")
    if rekey is not None:
        for bid, path, func, how in rekey.rows:
            print(f"rekey: {how or 'left out'}: {path} {func}" + (f" (was {bid})" if bid else ""))
        for bid in rekey.vanished:
            print(f"rekey: vanished: {bid}")
        if rekey.census_rev:
            print(f"lint_accepted --baseline --rekey-from: proof input = the census at {rekey.census_rev}", file=sys.stderr)
        print("lint_accepted --baseline --rekey: " + ", ".join(f"{k} {rekey.counts.get(k, 0)}" for k in
              ("same", "rename", "moved", "left out", "vanished")), file=sys.stderr)
    have = {fn for fn in (os.listdir(BASELINE_DIR) if os.path.isdir(BASELINE_DIR) else ())
            if fn.endswith(".yaml") and fn.split(".", 1)[0] in tools
            and (fn.endswith(".split.yaml") if split_only else not fn.endswith(".split.yaml"))}
    summary = ", ".join(f"{t} {counts[t]}" for t in tools)
    if mode == "--write":
        os.makedirs(BASELINE_DIR, exist_ok=True)
        for fn in sorted(have - set(files)):
            os.remove(os.path.join(BASELINE_DIR, fn))
        for fn, text in sorted(files.items()):
            with open(os.path.join(BASELINE_DIR, fn), "w", encoding="utf-8") as fh:
                fh.write(text)
        print(f"lint_accepted --baseline: wrote {len(files)} file(s): {summary}", file=sys.stderr)
        return 0
    if mode == "--check":
        bad = sorted(fn for fn in have | set(files) if fn not in files or fn not in have
                     or open(os.path.join(BASELINE_DIR, fn), encoding="utf-8").read() != files[fn])
        for fn in bad:
            print(f"lint_accepted --baseline: {os.path.join(BASELINE_DIR, fn)} differs from what {rev} gives")
        print(f"lint_accepted --baseline: {'DIFFERS' if bad else 'OK'} ({summary})", file=sys.stderr)
        return 1 if bad else 0
    print(f"lint_accepted --baseline: {summary} (not written; --write)", file=sys.stderr)
    return 0


if __name__ == "__main__":
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    sys.exit(main(sys.argv[1:]))

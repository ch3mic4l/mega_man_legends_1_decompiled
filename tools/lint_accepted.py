"""The accepted-findings list of devicelint and fakematch (`config/lint_accepted.yaml`; m7-linttool1fix2, orchestrator 2026-11-22 11:50).

No lint rule is relaxed for a shape a reviewer has cleared: the one finding is listed instead, exactly. An entry names

  id           the entry's name (printed as `ACCEPTED (<id>)`)
  tool         `devicelint` or `fakematch`
  rule         the finding's rule: devicelint `<Dn> <name>` (e.g. `D7 early-address`), fakematch `fakematch history`
  file         the source file, repository-relative (`src/ovl/st09/text_8010A13C.c`)
  function     the function the finding names
  text         the finding's text exactly as the tool prints it after `file:line: FUNC: [rule] ` (devicelint) or `file: ` (fakematch)
  body_sha256  devicelint: the SHA-256 of the function's definition as it is now (header to closing brace, raw bytes, `--body-hash`)
  commit       fakematch history: the full sha of the commit the finding is about; the text must name it (its first 12 digits) and it
               must be in the checked head's history
  review       the reviewer verdict file that cleared the finding (it must exist)
  ruling       the orchestrator ruling that accepted it

A finding matches an entry only when tool, rule, file, function and text are all equal and the hash (or the commit) still holds; then
the tool prints it as `ACCEPTED (<id>): ...` and does not count it. If the body changes by one byte, the text changes (a line shift in
the message included) or the commit is no longer named or reachable, the finding counts again. Nothing else is accepted.

The file is a restricted YAML subset read with the standard library (devicelint is stdlib-only): `#` comment lines, and a list of
mappings written `- key: "value"` / `  key: "value"`, every value a double-quoted JSON string. It is read only when a finding is about
to be printed. A missing file is an empty list; any other defect (an unknown or missing field, an empty value, a duplicate id, a
review file that does not exist, a bad hash or sha) is a load error (exit 2).
"""
import hashlib
import json
import os
import re
import subprocess

PATH = os.path.join("config", "lint_accepted.yaml")
COMMON = ("id", "tool", "rule", "file", "function", "text", "review", "ruling")
KEYED = {"devicelint": "body_sha256", "fakematch": "commit"}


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
        want = set(COMMON) | {KEYED[tool]}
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
        if tool == "devicelint" and not re.fullmatch(r"[0-9a-f]{64}", e["body_sha256"]):
            raise LoadError(f"{where}: entry {name}: body_sha256 is not 64 lower-case hex digits")
        if tool == "fakematch" and not re.fullmatch(r"[0-9a-f]{40}", e["commit"]):
            raise LoadError(f"{where}: entry {name}: commit is not a full 40-digit sha")
        if tool == "fakematch" and e["rule"] != "fakematch history":
            raise LoadError(f"{where}: entry {name}: the only fakematch rule is `fakematch history`")
        if tool == "devicelint" and not re.fullmatch(r"D\d+ [\w-]+", e["rule"]):
            raise LoadError(f"{where}: entry {name}: rule must be `<Dn> <name>`")
        review = e["review"] if os.path.isabs(e["review"]) else os.path.join(root, e["review"])
        if not os.path.isfile(review):
            raise LoadError(f"{where}: entry {name}: no reviewer verdict file {e['review']}")
    return entries


def body_sha256(source_text, func):
    """SHA-256 (hex) of `func`'s definition in `source_text` (decoded latin-1, as devicelint reads it: the raw bytes from its header to its
    closing brace), or None."""
    import devicelint      # here: devicelint imports this module
    f = devicelint.Src(source_text).funcs.get(func)
    if not f:
        return None
    return hashlib.sha256(source_text[f[1]:f[3] + 1].encode("latin-1")).hexdigest()   # devicelint reads files and git as latin-1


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
                 and e["function"] == func and e["text"] == text]
        if not cands:
            return None
        digest = body_sha256(source_text, func)
        for e in cands:
            if e["body_sha256"] == digest:
                return e["id"]
        return None

    def history(self, path, func, text, head):
        """The id of the fakematch history entry that accepts the finding `text` (as printed after `file: `), or None."""
        path = os.path.normpath(path)
        for e in self.entries():
            if (e["tool"] == "fakematch" and os.path.normpath(e["file"]) == path and e["function"] == func and e["text"] == text
                    and e["commit"][:12] in text and reachable(e["commit"], head, self.root)):
                return e["id"]
        return None


def reachable(commit, head, root="."):
    r = subprocess.run(["git", "merge-base", "--is-ancestor", commit, head], cwd=root, capture_output=True)
    return r.returncode == 0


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
    if argv == ["--check"]:
        try:
            n = len(Accepted().entries())
        except LoadError as e:
            print(f"lint_accepted: {e}", file=sys.stderr)
            return 2
        print(f"lint_accepted: {n} entr{'y' if n == 1 else 'ies'}", file=sys.stderr)
        return 0
    print("usage: lint_accepted.py --body-hash FILE FUNC | --check", file=sys.stderr)
    return 2


if __name__ == "__main__":
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    sys.exit(main(sys.argv[1:]))

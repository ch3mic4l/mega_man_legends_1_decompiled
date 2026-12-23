#!/usr/bin/env python3
"""m7-tipguard20a: does a lane tip also carry work nobody approved? (12-23: lane4's end e6d57e648d, added with `servbot tip add --only`
for one approved task, also held m7-optionpairs20a, whose review says CHANGES; `--only` switches Servbot's own list off.)

  tipguard.py REV --task TASK [--task ...] [--fixes TASK ...] [--note TEXT] [--lane LANE] [--base REV] [--repo DIR] [--queue mml]
              [--tasks-json FILE]
  tipguard.py --tip ID [--queue mml] ...        an open tip: REV, tasks, fixes and note as Servbot has them

Run it before `servbot tip add`; tools/orch_automerge.py runs the same check() on every ready tip before mergetip.sh. It reads only.
The commits are `git rev-list --no-merges BASE..REV` (every side, not first-parent: a merged-in branch's commits count). Each is one of:

  own       its subject names a task of the tip (--task)
  fixes     ... an earlier task named with --fixes, whose review asked for changes (the tip's tasks carry them) or approved
  approved  ... another task whose latest review approves
  carry     ... a task, or it is a commit, that the tip's note rules a carry: the word `carry=m7-NAME-rN,SHA,...` (no spaces; a task
            with its attempt; at least 7 digits of a commit)
  in base   BASE holds the same patch under another id (`git patch-id --verbatim`; found by the same subject anywhere in BASE's
            history, because `git cherry` stops at the merge base, and a lane that merged BASE since has the pick below it), and BASE
            did not revert it (`This reverts commit ID`)
  claims    it changes docs/claims.md only, or no file
  reviewed  it names no task, and it lies in the review range of a task that passes (approved, or behind --fixes): the report's field
            `Review range: A..B`, the same A..B stated in that task's latest review. Not when the range of a task that does not pass
            holds it too, nor when A..B also holds a commit (a claim row counts) that names such a task: then whose it is is not known.
            A pick (`git cherry-pick -x`, as tippick.py makes them) lies where its original lies, when both have the same patch
  HELD      everything else: another task with its verdict, or no task named

The task a subject names is read with tippick.py's grammar, `m7-` spelled out. A head (the text before the first `: `) with exactly
one task names the owner; in any other subject every task it names must pass, and an attempt left out stands for all of the task's.
A tip that names no task, a git or Servbot command that fails, and a record or `carry=` word that cannot be read HOLD the tip.
Whether the tip's own tasks (and so the fix rounds behind --fixes) are approved is Servbot's `ready`; here it is only printed.

Exit 0 nothing would be held, 1 something would be (or the check could not be made), 2 usage.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import NamedTuple

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1])]   # tools/orch, tools
from branches import integration_branch  # noqa: E402
import gitrec  # noqa: E402
import tippick  # noqa: E402

CLAIMS = "docs/claims.md"
APPROVED = "VERDICT: APPROVE"                                # config/servbot.yaml tips.approve (tests/test_orch_tipguard.py compares)
STATES = ("queued", "running", "parked", "ready", "done", "failed", "cancelled")   # Servbot's task states
FREE = ("own", "fixes", "approved", "carry", "in base", "claims", "reviewed")
FIELD = re.compile(r"(?im)^\W*review range\W*?[:=]\W*?([0-9a-f]{10,64})`?\.\.`?([0-9a-f]{10,64})(?![0-9a-z^~])")   # of a report
STATED = re.compile(r"(?<![0-9a-z])([0-9a-f]{10,64})`?\.\.`?([0-9a-f]{10,64})(?![0-9a-z^~])")                      # anywhere in a review


class GuardError(Exception):
    """The check cannot be made: the tip is held."""


class Row(NamedTuple):
    sha: str
    subject: str
    kind: str                # one of FREE, or HELD
    task: str                # the task it was judged by ("" when none)
    verdict: str


def git(repo, *args, inp=None, ok=(0,)):
    try:
        r = subprocess.run(["git", *args], cwd=repo, input=inp, capture_output=True, timeout=120)
    except (OSError, subprocess.SubprocessError) as e:
        raise GuardError(f"git {args[0]} did not finish: {str(e)[:120]}")
    if r.returncode not in ok:
        raise GuardError(f"git {args[0]} failed (exit {r.returncode}): {r.stderr.decode(errors='replace').strip()[:160]}")
    return r


def commit_id(repo, name):
    return git(repo, "rev-parse", "-q", "--verify", f"{name}^{{commit}}").stdout.decode().strip()


def log(repo, *args, form="%s"):
    try:
        return gitrec.log_records(git(repo, "log", "-z", "--no-merges", f"--format=%H%x00{form}", *args, "--").stdout, 2)
    except gitrec.GitRecordError as e:
        raise GuardError(str(e))


def files_of(repo, sha):
    text = git(repo, "diff-tree", "-z", "-r", "--root", "--no-commit-id", "--name-only", "--no-renames", sha).stdout
    return {x for x in text.decode("utf-8", "surrogateescape").split("\0") if x}


def patch_ids(repo, shas):
    """{sha: patch id}. --verbatim: an indentation change is a change; --full-index: a binary file counts by its blob ids."""
    if not shas:
        return {}
    diff = git(repo, "diff-tree", "--stdin", "-r", "-p", "--root", "--full-index", "--no-renames", "--no-ext-diff", "--no-textconv",
               inp=("\n".join(shas) + "\n").encode()).stdout
    ids = {}
    for line in git(repo, "patch-id", "--verbatim", inp=diff).stdout.decode().splitlines():
        m = re.fullmatch(r"([0-9a-f]{40,64}) ([0-9a-f]{40,64})", line)
        if not m:
            raise GuardError(f"git patch-id printed {line[:80]!r}")
        ids[m[2]] = m[1]
    return ids


def picks_in_base(repo, base, commits):
    """The COMMITS ([(sha, subject)]) whose patch a commit of BASE's history with the same subject has too, not reverted there."""
    wanted, twins = {s for _, s in commits}, {}
    for sha, subject in log(repo, base):
        if subject in wanted:
            twins.setdefault(subject, []).append(sha)
    here = [(c, s) for c, s in commits if s in twins]
    ids = patch_ids(repo, [c for c, _ in here] + sorted({t for ts in twins.values() for t in ts}))
    same = {c: [t for t in twins[s] if c in ids and ids.get(t) == ids[c]] for c, s in here}
    found = {t for ts in same.values() for t in ts}
    if not found:
        return set()
    text = git(repo, "log", "-F", "--format=%B", *(f"--grep=This reverts commit {t[:7]}" for t in sorted(found)), base, "--").stdout.decode(errors="replace")
    named_there = re.findall(r"This reverts commit ([0-9a-f]{7,64})", text)      # git writes the full id, a person perhaps a short one
    reverted = {t for t in found if any(t.startswith(x) for x in named_there)}
    return {c for c, ts in same.items() if ts and not reverted.intersection(ts)}


def servbot_json(*args):
    try:
        r = subprocess.run(["servbot", *args, "--json"], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError) as e:
        raise GuardError(f"servbot {' '.join(args[:2])} did not finish: {str(e)[:120]}")
    if r.returncode:
        raise GuardError(f"servbot {' '.join(args[:2])} failed (exit {r.returncode}): {(r.stderr or r.stdout).strip()[:160]}")
    try:
        return json.loads(r.stdout)
    except ValueError as e:
        raise GuardError(f"servbot {' '.join(args[:2])}: not JSON: {e}")


class Verdicts:
    """What Servbot's task list says of a task: its latest review that was not cancelled, Servbot's own rule for a tip."""

    def __init__(self, rows):
        if not isinstance(rows, list) or not rows:
            raise GuardError("Servbot's task list is empty or not a list")
        self.tasks, self.reviews, self.reports = {}, {}, {}
        for r in rows:
            if not isinstance(r, dict) or not isinstance(r.get("id"), str) or not isinstance(r.get("seq"), int) or r.get("state") not in STATES:
                raise GuardError(f"a task record of Servbot cannot be read: {str(r)[:120]}")
            if r.get("role") == "review":
                if r["state"] != "cancelled" and r.get("of"):
                    self.reviews.setdefault(r["of"], []).append(r)
                continue
            try:
                name, attempt = tippick.task_key(r["id"])
            except tippick.Stop:
                continue                                     # no m7 task's id; a subject that names it finds "no such task"
            self.tasks.setdefault(name, {})[attempt] = r["id"]
            self.reports[r["id"]] = r.get("report")

    def latest(self, tid):
        return max(self.reviews.get(tid, []), key=lambda r: r["seq"], default=None)

    def of_id(self, tid):
        latest = self.latest(tid)
        if latest is None:
            return "no review"
        if latest["state"] == "done":
            return "APPROVE" if latest.get("note") == APPROVED else "CHANGES"
        return "review failed" if latest["state"] == "failed" else "review not finished"

    def of(self, name, attempt):
        """The verdict of `m7-NAME rN`; with no attempt, the first that is not APPROVE among all the task's attempts."""
        have = self.tasks.get(name, {})
        ids = list(have.values()) if attempt is None else [have[attempt]] if attempt in have else []
        if not ids:
            return "no such task"
        return next((v for v in map(self.of_id, ids) if v != "APPROVE"), "APPROVE")


def text_of(path):
    """A report's or review's text; "" when there is none (then it vouches for nothing)."""
    if not path:
        return ""
    try:
        return Path(path).read_text(errors="replace")
    except FileNotFoundError:
        return ""
    except OSError as e:
        raise GuardError(f"{path} cannot be read: {e}")


def ranges(repo, verdicts):
    """[(key, task id, A, B)], full ids: the review range each m7 task's report gives. One git cannot resolve is left out: it vouches
    for nothing, and a commit git does not have is no descendant of one it has."""
    given = []
    for name, attempts in verdicts.tasks.items():
        for attempt, tid in attempts.items():
            m = FIELD.search(text_of(verdicts.reports[tid]))
            if m:
                given.append(((name, attempt), tid, m[1], m[2]))
    if not given:
        return []
    lines = git(repo, "cat-file", "--batch-check=%(objectname) %(objecttype)",
                inp="".join(f"{a}\n{b}\n" for *_, a, b in given).encode()).stdout.decode().splitlines()
    if len(lines) != 2 * len(given):
        raise GuardError(f"git cat-file answered {len(lines)} of {2 * len(given)} names")
    full = [m[1] if (m := re.fullmatch(r"([0-9a-f]{40,64}) commit", x)) else None for x in lines]
    return [(key, tid, full[2 * i], full[2 * i + 1]) for i, (key, tid, *_) in enumerate(given) if full[2 * i] and full[2 * i + 1]]


def originals(repo, loose):
    """{sha: {the commits a LOOSE one was picked from}}: named by git's own line of `cherry-pick -x`, there, and with the same patch
    (else what was reviewed is not what the tip holds)."""
    said = {}
    for sha, body in log(repo, "--no-walk", *loose, form="%B"):
        ids = re.findall(r"(?m)^\(cherry picked from commit ([0-9a-f]{40}|[0-9a-f]{64})\)$", body)
        if ids:
            said[sha] = ids
    asked = sorted({x for ids in said.values() for x in ids})
    if not asked:
        return {}
    lines = git(repo, "cat-file", "--batch-check=%(objectname) %(objecttype)", inp=("\n".join(asked) + "\n").encode()).stdout.decode().splitlines()
    if len(lines) != len(asked):
        raise GuardError(f"git cat-file answered {len(lines)} of {len(asked)} originals")
    there = {x for x, line in zip(asked, lines) if line == f"{x} commit"}
    patch = patch_ids(repo, sorted(there | set(said)))
    return {sha: {x for x in ids if x in there and sha in patch and patch.get(x) == patch[sha]} for sha, ids in said.items()}


def reviewed(repo, base, rev, loose, suspect, verdicts, passes):
    """{sha: (key, verdict)} of the LOOSE commits (no task named) that a passing task's review range holds, by the rule at the top.
    SUSPECT(sha, subject) says if a commit names a task which does not pass, PASSES(key, verdict) if a task passes."""
    given = ranges(repo, verdicts)
    if not given:
        return {}
    ends = sorted({x for *_, a, b in given for x in (a, b)} | {rev})
    parents = {}
    for line in git(repo, "rev-list", "--parents", "--stdin", inp=("\n".join([*ends, f"^{base}"]) + "\n").encode()).stdout.decode().splitlines():
        sha, *up = line.split(" ")
        parents[sha] = up
    if not set(loose) <= set(parents):
        raise GuardError("git rev-list --parents does not list every commit of the tip")

    where = {}                                               # a commit or its original: the LOOSE commits it stands for
    for c in loose:
        where.setdefault(c, set()).add(c)
    for c, xs in originals(repo, loose).items():
        for x in xs:
            where.setdefault(x, set()).add(c)

    def above(end):                                          # END and its ancestors that BASE does not have
        seen, todo = set(), [end]
        while todo:
            x = todo.pop()
            if x in parents and x not in seen:
                seen.add(x)
                todo += parents[x]
        return seen

    vouch, refuse, dirty = {}, set(), {}
    for key, tid, a, b in given:
        inside = above(b) - above(a)
        hit = set().union(*(where[x] for x in inside.intersection(where)))
        if not hit:
            continue
        v = verdicts.of_id(tid)
        if not passes(key, v):
            refuse |= hit
            continue
        stated = STATED.findall(text_of(verdicts.latest(tid).get("report")))
        if not any(a.startswith(x) and b.startswith(y) for x, y in stated):
            continue
        if (a, b) not in dirty:                              # the range's own commits, also those the tip does not hold
            dirty[a, b] = any(suspect(sha, subject) for sha, subject in log(repo, f"{a}..{b}", f"^{base}"))
        if not dirty[a, b]:
            for c in hit:
                vouch.setdefault(c, (key, v))
    return {c: w for c, w in vouch.items() if c not in refuse}


def named(subject):
    """The tasks SUBJECT names: the one its head names, else every one in it."""
    head = list(dict.fromkeys(tippick.mentions(subject.split(": ", 1)[0], prefixed=True))) if ": " in subject else []
    return head if len(head) == 1 else list(dict.fromkeys(tippick.mentions(subject, prefixed=True)))


def show(key):
    return f"m7-{key[0]}" + (f" r{key[1]}" if key[1] else "")


def keys(ids, what):
    try:
        return [tippick.task_key(x) for x in ids]
    except (tippick.Stop, AttributeError, TypeError) as e:
        raise GuardError(f"{what} cannot be read: {e}")


def covers(have, key):
    """KEY is one of HAVE: the same name, and the same attempt where both give one."""
    return any(n == key[0] and (a is None or key[1] is None or a == key[1]) for n, a in have)


def carries(note):
    """(tasks, commit prefixes) of the note's `carry=` words."""
    tasks, commits = [], []
    for word in re.findall(r"(?<!\S)carry=(\S*)", note or ""):
        for x in word.split(","):
            if re.fullmatch(r"[0-9a-f]{7,64}", x):
                commits.append(x)
            elif re.fullmatch(r"(?:mml-)?m7-\S+-r\d+", x):
                tasks += keys([x], "the note's carry= word")
            else:
                raise GuardError(f"the note's carry= word has {x[:60]!r}: want m7-NAME-rN or 7 or more digits of a commit")
    return tasks, commits


def judge(repo, base, rev, tasks, fixes, note, rows):
    """[Row] of BASE..REV. ROWS() gives Servbot's task list, asked only when a commit names no task, or one that is not the tip's own."""
    base, rev = commit_id(repo, base), commit_id(repo, rev)
    commits = log(repo, f"{base}..{rev}")
    count = git(repo, "rev-list", "--no-merges", "--count", f"{base}..{rev}").stdout.decode().strip()
    if count != str(len(commits)):
        raise GuardError(f"git log lists {len(commits)} commit(s) of {base[:10]}..{rev[:10]}, git rev-list counts {count!r}")
    if not commits:
        return []                                            # already in BASE, or merge commits only
    if not tasks:
        raise GuardError("the tip names no task")
    own, fixed = keys(tasks, "the tip's task list"), keys(fixes, "the tip's fixes list")
    ruled, ruled_commits = carries(note)
    for x in ruled_commits:
        if sum(c.startswith(x) for c, _ in commits) > 1:
            raise GuardError(f"the note's carry={x} fits more than one commit")
    picked = picks_in_base(repo, base, commits)
    verdicts, res = None, []

    def verdict(key):
        nonlocal verdicts
        if verdicts is None:
            verdicts = Verdicts(rows())
        return verdicts.of(*key)

    def passes(key, v):
        return v == "APPROVE" or (v == "CHANGES" and covers(fixed, key))

    for sha, subject in commits:
        names = named(subject)
        if files_of(repo, sha) <= {CLAIMS}:
            res.append(Row(sha, subject, "claims", "", ""))
        elif sha in picked:
            res.append(Row(sha, subject, "in base", "", ""))
        elif any(sha.startswith(x) for x in ruled_commits):
            res.append(Row(sha, subject, "carry", "", ""))
        elif not names:
            res.append(Row(sha, subject, "HELD", "", ""))
        else:
            kinds = []
            for key in names:
                if covers(own, key):
                    kinds.append(("own", key, ""))
                    continue
                v = verdict(key)
                kind = ("approved" if v == "APPROVE" else "fixes" if v == "CHANGES" and covers(fixed, key)
                        else "carry" if key[1] and covers(ruled, key) else "HELD")
                kinds.append((kind, key, v))
            kind, key, v = next((k for k in kinds if k[0] == "HELD"), kinds[0])
            res.append(Row(sha, subject, kind, show(key), v))
    loose = [r.sha for r in res if r.kind == "HELD" and not r.task]
    if loose:
        verdicts = verdicts or Verdicts(rows())

        def suspect(sha, subject):
            return sha not in picked and any(not covers(own, k) and not passes(k, verdict(k)) for k in named(subject))

        by = reviewed(repo, base, rev, loose, suspect, verdicts, passes)
        res = [r._replace(kind="reviewed", task=show(by[r.sha][0]), verdict=by[r.sha][1]) if r.sha in by else r for r in res]
    return res


def held(rows):
    """([what holds the tip], in words; [its identity]: the tasks and commits)."""
    groups, loose = {}, []
    for r in rows:
        if r.kind in FREE:
            continue
        if r.task:
            groups.setdefault((r.task, r.verdict), []).append(r.sha)
        else:
            loose.append(r.sha)
    words = [f"{t} ({v}, {len(c)} commit{'s' * (len(c) > 1)})" for (t, v), c in groups.items()]
    if loose:
        words.append(f"{len(loose)} commit{'s' * (len(loose) > 1)} naming no task ({', '.join(c[:10] for c in loose[:6])}{', ...' * (len(loose) > 6)})")
    return words, sorted({t for t, _ in groups}) + sorted(loose)


def way_out(lane, tasks):
    return (f"way out: tools/orch/tippick.py {tasks[0] if tasks else 'TASK'} --lane {lane or 'LANE'} --branch NAME (a tip of its own commits); "
            "or name a task whose fix round is in the tip with --fixes; or a ruled carry in the note: carry=m7-NAME-rN,SHA")


def check(repo, base, rev, tasks, fixes, note, lane, rows):
    """(None, []) when the tip may merge, else (why it is held, its identity). Never raises: what cannot be checked is held."""
    try:
        words, who = held(judge(repo, base, rev, tasks, fixes, note, rows))
    except Exception as e:                                   # noqa: BLE001 - a fault of the check itself must hold the tip too
        return f"what it carries could not be checked: {e if isinstance(e, GuardError) else repr(e)}", ["unchecked"]
    if not who:
        return None, []
    return f"its branch also carries work that is not approved: {'; '.join(words)}. {way_out(lane, tasks)}", who


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("rev", nargs="?")
    p.add_argument("--tip", metavar="ID", help="an open tip of Servbot instead of REV and its tasks")
    p.add_argument("--task", action="append", default=[])
    p.add_argument("--fixes", action="append", default=[])
    p.add_argument("--note", default="")
    p.add_argument("--lane", default="")
    p.add_argument("--base", help="default: the integration branch (tools/branches.py)")
    p.add_argument("--repo", default=".")
    p.add_argument("--queue", default="mml")
    p.add_argument("--tasks-json", metavar="FILE", help="a saved `servbot ls --all --json` instead of asking Servbot")
    a = p.parse_args(argv)
    if bool(a.rev) == bool(a.tip) or (a.tip and (a.task or a.fixes or a.note or a.lane)):
        p.error("give REV with --task, or --tip ID alone")
    if a.rev and not a.task:
        p.error("REV needs at least one --task")
    try:
        if a.tip:
            t = servbot_json("tip", "show", a.tip)
            a.rev, a.task, a.fixes, a.note, a.lane = t["rev"], t["tasks"], t["fixes"], t["note"] or "", t["lane"]
        rows = json.loads(Path(a.tasks_json).read_text()) if a.tasks_json else servbot_json("ls", "--all", "--queue", a.queue)
        verdicts = Verdicts(rows)
        found = judge(a.repo, a.base or integration_branch(), a.rev, a.task, a.fixes, a.note, lambda: rows)
        for x in a.task:
            print(f"tipguard: the tip's task {x}: {verdicts.of(*tippick.task_key(x))} (Servbot decides)")
    except (GuardError, tippick.Stop, OSError, ValueError, KeyError, TypeError) as e:
        print(f"tipguard: HELD: what the tip carries could not be checked: {e!r}" if not isinstance(e, GuardError) else
              f"tipguard: HELD: what the tip carries could not be checked: {e}")
        return 1
    for r in found:
        print(f"  {r.kind:8} {r.sha[:10]} {f'[{r.task}{f': {r.verdict}' if r.verdict else ''}] ' if r.task else ''}{r.subject[:110]}")
    words, who = held(found)
    if who:
        print(f"tipguard: HELD: {'; '.join(words)}. {way_out(a.lane, a.task)}")
        return 1
    print(f"tipguard: OK: {len(found)} commit(s), nothing unapproved")
    return 0


if __name__ == "__main__":
    sys.exit(main())

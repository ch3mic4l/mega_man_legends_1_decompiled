#!/usr/bin/env python3
"""SR7-Q1 (b), user 2026-12-06 10:2x: squash a lane's disclosed red run START..END into ONE commit and
re-create every later commit with its ORIGINAL tree, message, author and committer (parents remapped).

  lanerebuild.py TIP START END TASK [--write REF]

No file content changes (every new commit reuses an existing, already-hooked tree), so the end tree is
identical by construction; the script verifies it. Without --write it only prints the plan and the new tip.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import filenames  # noqa: E402

def g(*a, env=None, inp=None):
    return subprocess.run(["git", *a], check=True, capture_output=True, text=True, env=env, input=inp).stdout.strip()

def meta(c):
    f = g("show", "-s", "--format=%an%x00%ae%x00%aI%x00%cn%x00%ce%x00%cI%x00%T%x00%P", c).split("\0")
    return dict(an=f[0], ae=f[1], ad=f[2], cn=f[3], ce=f[4], cd=f[5], tree=f[6], parents=f[7].split())

def mk(tree, parents, msg, m):
    env = dict(os.environ, GIT_AUTHOR_NAME=m["an"], GIT_AUTHOR_EMAIL=m["ae"], GIT_AUTHOR_DATE=m["ad"],
               GIT_COMMITTER_NAME=m["cn"], GIT_COMMITTER_EMAIL=m["ce"], GIT_COMMITTER_DATE=m["cd"])
    a = ["commit-tree", tree]
    for p in parents: a += ["-p", p]
    return g(*a, env=env, inp=msg)

def need(ok, why):
    """Validation that `python -O` cannot strip (slcmd1 review P3 5): exit 1 with WHY, before any ref is written."""
    if not ok:
        raise SystemExit(f"lanerebuild: {why}")

def main_checkout():
    """The main checkout (the parent of git's common dir), so the map lands in ~/MML1/.team/orch even when
    --repo names a lane worktree (slcmd1 review P3 5)."""
    return Path(g("rev-parse", "--path-format=absolute", "--git-common-dir")).parent

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tip")
    parser.add_argument("start")
    parser.add_argument("end")
    parser.add_argument("task", help="task slug for the commit and map")
    parser.add_argument("--repo", type=Path, default=Path.cwd())
    parser.add_argument("--write", metavar="REF", help="write only a refs/rebuild/... ref; never moves a branch")
    parser.add_argument("--map-file", type=Path, help="map destination (with --write; default MAIN/.team/orch/rebuild-map-TASK.txt, MAIN = the main checkout of REPO)")
    args = parser.parse_args()
    if not args.task or any(c not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-" for c in args.task):
        parser.error("TASK must be a single task slug")
    if args.write and not args.write.startswith("refs/rebuild/"):
        parser.error("--write must name refs/rebuild/...")
    if args.map_file and not args.write:
        parser.error("--map-file requires --write")
    os.chdir(args.repo)
    out = args.write
    tip, start, end = (g("rev-parse", "--verify", f"{x}^{{commit}}") for x in (args.tip, args.start, args.end))
    task = args.task
    g("merge-base", "--is-ancestor", start, end)
    sm = meta(start)
    need(len(sm["parents"]) == 1, "START must have one parent")
    base = sm["parents"][0]
    run = g("rev-list", "--reverse", f"{base}..{end}").split()
    need(run and run[0] == start, "START..END is not a single line from START")
    need(not g("rev-list", "--merges", f"{base}..{end}"), "merge inside the red run")
    g("merge-base", "--is-ancestor", end, tip)
    subj = [g("show", "-s", "--format=%h %s", c) for c in run]
    em = meta(end)
    msg = (f"[squash] {task}: {len(run)} commits {start[:10]}..{end[:10]} as one commit (SR7-Q1 (b), user 2026-12-06)\n\n"
           f"Golden rule 3: the commits in this run failed make check at their own SHA (disclosed in the {task}\n"
           f"report); the run ends at the commit that repairs it. Tree = {end[:10]}'s tree. Original commits:\n"
           + "".join(f"- {s}\n" for s in subj))
    sq = mk(em["tree"], [base], msg, em)
    mp = {end: sq}
    runset = set(run)
    later = g("rev-list", "--reverse", "--topo-order", f"{end}..{tip}").split()
    path = set(g("rev-list", "--ancestry-path", f"{end}..{tip}").split())
    for c in later:
        m = meta(c)
        bad = [p for p in m["parents"] if p in runset and p != end]
        need(not bad, f"{c} has a parent inside the red run: {bad}")
        if c not in path:
            continue
        mp[c] = mk(m["tree"], [mp.get(p, p) for p in m["parents"]], g("show", "-s", "--format=%B", c) + "\n", m)
    new = mp.get(tip, tip)
    need(meta(new)["tree"] == meta(tip)["tree"], "TREE DIFFERS")  # the key safety check: never skipped
    print(f"squash {sq} ({len(run)} commits); rewritten {len(mp) - 1} later commits; old tip {tip[:10]} -> new tip {new}")
    print("tree identical: yes;", g("rev-list", "--count", new), "commits reachable (old", g("rev-list", "--count", tip) + ")")
    if out:
        g("update-ref", out, new)
        map_file = args.map_file or main_checkout() / ".team/orch" / filenames.cap(f"rebuild-map-{task}", ".txt")
        map_file.parent.mkdir(parents=True, exist_ok=True)
        with map_file.open("w") as f:
            f.write(f"# {task} rebuild (SR7-Q1 (b)): old -> new; squash of {start}..{end} = {sq}\n")
            for o, n in mp.items(): f.write(f"{o} {n}\n")
        print("wrote", out)

if __name__ == "__main__":
    main()

"""Tests for tools/team.sh: the reviewer-start retry logic (.team/team-retry-r1-task.md) and the
mml-automater handling and the grid layout (.team/teamlayout-r1-task.md, .team/team-grid-r1-task.md).

Runs the real script, in the foreground, against a stateful stub `herdr` on PATH -- never the real
herdr, so no live pane is touched. The stub keeps its state in a JSON file (panes, agents) and can be
told to fail a given call a given number of times via a scenario file:

  * `start_failures`: list of failures for successive `agent start mml-reviewer` calls; each is
    `{"code": ..., "holder": "own"|"other"|None, "stale": bool}`. A failed start with "stale" leaves
    a dead registration for mml-reviewer on the reviewer pane (as a self-updated Codex does).
  * `clear_failures`: failures for successive `agent rename <pane> --clear` calls; each is `{"code": ...,
    "vanish": bool, "holder": "other"|None, "list_mode": ...}`: "vanish" drops the pane's registration as the call
    arrives (the 2026-10-06 incident), "holder" moves the name to another pane, "list_mode" sets what `agent list` answers.
  * `prompt_failures`: same idea for `agent prompt mml-reviewer` (the /rename step).
  * `brief_failures`: same again for the brief prompt to mml-reviewer; each is `{"code": ...,
    "vanish": bool, "holder": "other"|None, "agent_on_pane": bool}`. "vanish" drops the reviewer's
    registration (a Codex that exited and took its registration with it); "holder" then registers the
    name on another pane; "agent_on_pane" leaves an agent registered on the reviewer pane under another name;
    "swap_terminal" / "pane_gone" make the reviewer pane's terminal differ / the pane disappear.

Layout scenario: `automater` ("same"|"other"|None) puts an mml-automater agent in our tab (below the
orchestrator, or beside it with `automater_below=False`), in another tab, or nowhere; `third_pane` adds an
unrelated pane to our tab. Each tab is a tree of splits (leaves are pane ids), like herdr's: `pane split` splits
one pane, `pane move` takes a pane out of its tree (`--new-tab`) or beside a target pane (`--tab ... --target-pane
... --split ...`, the new tab or the old one disappearing when it is empty; `move_fails` "out"|"back"|"all" makes
those calls fail, "out_moved" moves the pane and then reports an error, `move_noop` "out"|"back" answers
`changed:false`), `pane layout` reports the rects of a 187x60 area and every split's rect, direction and stored ratio,
and `pane resize` validates its arguments and, like herdr, moves the nearest enclosing split along the resize axis by a
signed ratio delta (right/down +, left/up -); `resize_fails` fails it, `resize_noop` makes it succeed without changing
anything. `ratio_override` maps the index of a `pane split` call (0 = the coder's) or "move" (a pane moved back) to the
ratio herdr "stores" instead of the one asked for; `bad_origin` shifts every split's reported rect off any pane.
`orphans` seeds the orchestrator's state file; `agent_get_modes` maps a pane to a malformed `agent get` answer;
`coder2` / `coder3` / `coder4` ("ok"|"missing"|"not_worktree"|"wrong_branch") set up the second / third / fourth coder's
worktree (a real git repo as the project dir, the worktree next to it at $HOME/MML1-decomp on `decomp` / $HOME/MML1-lane3
on `lane3` / $HOME/MML1-lane4 on `lane4`), `reviewer2` (default off: the script runs with MML_REVIEWER2=0 so the older
cases keep their layout) enables the second reviewer, `start_fail_names` makes `agent start` of those names fail and
`start_failures2` is `start_failures` for mml-reviewer2. A started Codex has the title "Codex"; `/rename X` makes
`agent get` answer `terminal_title_stripped` "X | MML1", except that `rename_ignore` ({agent name: n}) makes the
first n renames of that agent leave it unchanged. `reviewer3` (default off, like `reviewer2`) enables the third
reviewer and `start_failures3` is `start_failures` for mml-reviewer3; `automater_unnamed` ("MML Automater" or another
title) makes the automater an agent with no name (listed by `agent list` without one) and that session title;
`extra_in_tab` puts the `extra_agents` panes into our tab, `extra_unnamed` adds unnamed agent panes (pane, title) to it;
`agent_fields` / `pane_fields` ({pane: {field: value}}, "DELETE" removes the field) override fields of the
`agent get` / `pane get` answer; `name_on_get` ({pane: name}) registers that name on the agent as `agent get` reads it, and `pane_get_fails` lists panes
whose `pane get` always fails.

Cases: a reviewer brief that fails agent_not_found restarts Codex in our pane and re-briefs, but only when the
name is truly unheld; otherwise (or after the attempt bound) it dies. agent_name_taken held by our own pane recovers; held by another pane dies (and never clears
the other pane's name); agent_not_running and unrelated errors behave as before; retries stay bounded.
"""

import json
import os
import signal
import subprocess
import textwrap
import time
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
TEAM_SH = REPO / "tools" / "team.sh"

STUB = textwrap.dedent(
    r'''
    #!/usr/bin/env python3
    import json, os, sys, time

    state_path = os.environ["STUB_STATE"]
    st = json.load(open(state_path))
    args = sys.argv[1:]
    st["calls"].append(args)

    def save():
        json.dump(st, open(state_path, "w"))

    # raw `agent list` / `pane get` answers (PANE / TERM stand for the reviewer pane / its terminal)
    LIST_MODES = {
        "empty": '{"result":{"agents":[]}}',
        "unnamed_other": '{"result":{"agents":[{"pane_id":"w9:p999","terminal_id":"term_999"}]}}',
        "empty_object": '{"result":{"agents":[{}]}}',
        "null_entry": '{"result":{"agents":[null]}}',
        "string_entry": '{"result":{"agents":["mml-coder"]}}',
        "no_pane_id": '{"result":{"agents":[{"name":"other"}]}}',
        "empty_pane_id": '{"result":{"agents":[{"pane_id":"","name":"other"}]}}',
        "number_pane_id": '{"result":{"agents":[{"pane_id":7,"name":"other"}]}}',
        "number_name": '{"result":{"agents":[{"pane_id":"w9:p999","name":7}]}}',
        "null_name": '{"result":{"agents":[{"pane_id":"w9:p999","name":null}]}}',
        "missing_agents": '{"result":{}}',
        "agents_object": '{"result":{"agents":{}}}',
        "agents_null": '{"result":{"agents":null}}',
        "invalid_json": 'not json',
    }
    PANE_GET_MODES = {
        "no_pane": '{"result":{}}',
        "pane_null": '{"result":{"pane":null}}',
        "pane_string": '{"result":{"pane":"PANE"}}',
        "no_terminal_id": '{"result":{"pane":{"pane_id":"PANE"}}}',
        "no_pane_id": '{"result":{"pane":{"terminal_id":"TERM"}}}',
        "number_terminal_id": '{"result":{"pane":{"pane_id":"PANE","terminal_id":7}}}',
        "invalid_json": 'not json',
    }

    def out(result):
        save()
        print(json.dumps({"result": result}))
        sys.exit(0)

    def fail(code, message="stub"):
        save()
        print(json.dumps({"error": {"code": code, "message": message}}), file=sys.stderr)
        sys.exit(1)

    def by_target(t):
        for a in st["agents"]:
            if a["name"] == t or a["pane_id"] == t:
                return a
        return None

    # ---- layout model: a tab is a tree; a leaf is a pane id, a split {"d": right|down, "r": ratio, "a": first, "b": second}
    AREA = {"x": 0, "y": 0, "width": 187, "height": 60}

    def leaves(n):
        return [n] if isinstance(n, str) else leaves(n["a"]) + leaves(n["b"])

    def tab_of(p):
        for t_, tree in st["tabs"].items():
            if p in leaves(tree):
                return t_
        return st["pane_tab"].get(p, "w9:t1")

    def remove(n, p):
        if isinstance(n, str):
            return None if n == p else n
        a_, b_ = remove(n["a"], p), remove(n["b"], p)
        if a_ is None:
            return b_
        if b_ is None:
            return a_
        return dict(n, a=a_, b=b_)

    def insert_beside(n, target, p, d, r):
        if isinstance(n, str):
            return {"d": d, "r": r, "a": n, "b": p} if n == target else n
        return dict(n, a=insert_beside(n["a"], target, p, d, r), b=insert_beside(n["b"], target, p, d, r))

    def nearest_split(n, p, axis):
        """The innermost split along `axis` that encloses pane p (herdr's resize target)."""
        if isinstance(n, str) or p not in leaves(n):
            return None
        inner = nearest_split(n["a"], p, axis) or nearest_split(n["b"], p, axis)
        return inner or (n if n["d"] == axis else None)

    def place(n, r, panes, splits, sid):
        if isinstance(n, str):
            panes.append({"pane_id": n, "rect": dict(r)})
            return
        if n["d"] == "right":
            w = int(r["width"] * n["r"] + 0.5)
            ra, rb = dict(r, width=w), dict(r, x=r["x"] + w, width=r["width"] - w)
        else:
            h = int(r["height"] * n["r"] + 0.5)
            ra, rb = dict(r, height=h), dict(r, y=r["y"] + h, height=r["height"] - h)
        rect = dict(r, x=r["x"] + 7, y=r["y"] + 7) if st["bad_origin"] else dict(r)
        splits.append({"id": sid, "direction": n["d"], "ratio": n["r"], "rect": rect})
        place(n["a"], ra, panes, splits, sid + "0")
        place(n["b"], rb, panes, splits, sid + "1")

    def override(obj, fields):  # a scenario's field overrides for one answer; "DELETE" removes the field
        obj = dict(obj)
        for k, v in (fields or {}).items():
            if v == "DELETE":
                obj.pop(k, None)
            else:
                obj[k] = v
        return obj

    cmd = args[0:2]
    if cmd == ["agent", "get"] and args[2] in st["agent_get_modes"]:
        mode = st["agent_get_modes"][args[2]]
        if mode == "fail_other":
            fail("internal_error")
        save()
        print({"no_result": "{}", "empty_result": '{"result":{}}', "no_agent_name": '{"result":{"agent":{}}}',
               "agent_not_object": '{"result":{"agent":"mml-coder"}}', "agent_null": '{"result":{"agent":null}}',
               "name_number": '{"result":{"agent":{"name":7}}}', "invalid_json": "not json",
               "null_name": '{"result":{"agent":{"name":null}}}'}[mode])
        sys.exit(0)
    elif cmd == ["agent", "get"]:
        a = by_target(args[2])
        if not a:
            fail("agent_not_found")
        if args[2] in st["name_on_get"]:  # the agent is registered under this name just before it is read
            a["name"] = st["name_on_get"][args[2]]
        # herdr omits the name of an unnamed agent here too (as in the list)
        out({"agent": override({k: v for k, v in a.items() if k not in ("unnamed_listed",) and not (k == "name" and not v)},
                               st["agent_fields"].get(args[2]))})
    elif cmd == ["agent", "list"] and st.get("list_mode"):
        if st["list_mode"] == "fail":
            fail("internal_error")
        save()
        print(LIST_MODES[st["list_mode"]].replace("PANE", st["list_pane"]))
        sys.exit(0)
    elif cmd == ["agent", "list"]:
        # herdr omits the name of an unnamed agent; the stub lists only those a scenario marks "unnamed_listed"
        out({"agents": [a if a["name"] else {k: v for k, v in a.items() if k not in ("name", "unnamed_listed")}
                        for a in st["agents"] if a["name"] or a.get("unnamed_listed")]})
    elif cmd == ["agent", "rename"] and "--clear" in args and st["clear_failures"]:
        sc = st["clear_failures"].pop(0)
        if sc.get("vanish"):  # the dead registration is dropped on its own, as the call arrives
            st["agents"] = [a for a in st["agents"] if a["pane_id"] != args[2]]
        if sc.get("holder") == "other":
            st["agents"] = [a for a in st["agents"] if a["pane_id"] != args[2]]
            st["agents"].append({"name": "mml-reviewer", "pane_id": "w9:p999", "terminal_id": "term_999"})
        if sc.get("list_mode"):
            st["list_mode"], st["list_pane"] = sc["list_mode"], args[2]
        fail(sc["code"], sc.get("message", "agent target does not currently host an agent"))
    elif cmd == ["agent", "rename"]:
        a = by_target(args[2])
        if not a:
            fail("agent_not_found")
        a["name"] = "" if "--clear" in args else args[3]
        out({"agent": a})
    elif cmd == ["pane", "list"]:
        out({"panes": [{"pane_id": p, "terminal_id": t} for p, t in st["panes"].items()]})
    elif cmd == ["pane", "get"] and st.get("pane_get_mode") and args[2] == st["pane_get_pane"]:
        if st["pane_get_mode"] == "fail":
            fail("internal_error")
        save()
        print(PANE_GET_MODES[st["pane_get_mode"]].replace("PANE", args[2]).replace("TERM", st["panes"][args[2]]))
        sys.exit(0)
    elif cmd == ["pane", "get"]:
        p = args[2]
        if p in st["pane_get_fails"]:
            fail("internal_error", "simulated")
        if st.get("moved") and p in st["get_fails_after_move"] and st["get_fail_n"] != 0:
            # a lookup that fails once the pane has been moved (get_fail_n times, or always when it is -1)
            st["get_fail_n"] -= 1 if st["get_fail_n"] > 0 else 0
            fail("internal_error", "simulated")
        if p not in st["panes"]:
            fail("pane_not_found")
        out({"pane": override({"pane_id": p, "terminal_id": st["panes"][p], "tab_id": tab_of(p)}, st["pane_fields"].get(p))})
    elif cmd == ["pane", "layout"]:
        p = args[args.index("--pane") + 1]
        if p not in st["panes"]:
            fail("pane_not_found")
        tab = tab_of(p)
        panes, splits = [], []
        place(st["tabs"][tab], dict(AREA), panes, splits, "split_0")
        out({"layout": {"area": dict(AREA), "panes": panes, "splits": splits, "tab_id": tab}})
    elif cmd == ["pane", "resize"]:
        # exactly: resize --pane <id> --direction left|right|up|down --amount <positive float>
        try:
            flags = dict(zip(args[2::2], args[3::2]))
            assert len(args) == 8 and set(flags) == {"--pane", "--direction", "--amount"}
            pane, direction, amount = flags["--pane"], flags["--direction"], float(flags["--amount"])
            assert direction in ("left", "right", "up", "down") and amount > 0
        except (AssertionError, ValueError):
            fail("invalid_args", " ".join(args))
        if pane not in st["panes"] or tab_of(pane) not in st["tabs"]:
            fail("pane_not_found")
        if st["resize_fails"]:
            fail("resize_failed")
        if not st["resize_noop"]:
            axis = "down" if direction in ("up", "down") else "right"
            node = nearest_split(st["tabs"][tab_of(pane)], pane, axis)
            if node is not None:
                node["r"] += amount if direction in ("right", "down") else -amount
        out({"type": "ok"})
    elif cmd == ["pane", "move"]:
        pane, flags = args[2], args[3:]
        new_tab = "--new-tab" in flags
        allowed = {"--new-tab", "--label", "--no-focus"} if new_tab else {"--tab", "--target-pane", "--split", "--ratio", "--no-focus"}
        if [f for f in flags if f.startswith("--") and f not in allowed]:
            fail("invalid_args", " ".join(args))
        kind = "out" if new_tab else "back"
        if pane not in st["panes"]:
            fail("pane_not_found")
        if st["move_fails"] in (kind, "all"):
            fail("move_failed", "simulated")
        if st["move_noop"] == kind:
            out({"move_result": {"changed": False, "reason": "same_tab"}})
        src = tab_of(pane)
        rest = remove(st["tabs"][src], pane)
        if rest is None:
            del st["tabs"][src]
        else:
            st["tabs"][src] = rest
        if new_tab:
            st["next_tab"] += 1
            dest = "w9:t%d" % st["next_tab"]
            st["tabs"][dest] = pane
        else:
            dest = flags[flags.index("--tab") + 1]
            target = flags[flags.index("--target-pane") + 1]
            ratio = float(flags[flags.index("--ratio") + 1]) if "--ratio" in flags else 0.5
            ratio = st["ratio_override"].get("move", ratio)
            st["tabs"][dest] = insert_beside(st["tabs"][dest], target, pane, flags[flags.index("--split") + 1], ratio)
        if new_tab:
            st["moved"] = True
            if st.get("reuse_after_move"):
                # a Herdr restart while parked: the automater's terminal now has a new pane id, and the old id
                # belongs to an unrelated terminal, in the home tab or in a tab of its own
                st["panes"]["w9:p51"] = st["panes"][pane]
                st["tabs"][dest] = "w9:p51"
                for a_ in st["agents"]:
                    if a_["pane_id"] == pane:
                        a_["pane_id"] = "w9:p51"
                st["panes"][pane] = "term_77"
                if st["reuse_after_move"] == "home":
                    st["tabs"][src] = insert_beside(st["tabs"][src], "w9:p1", pane, "down", 0.5)
                else:
                    st["tabs"]["w9:t3"] = pane
        if st["move_fails"] == "out_moved" and new_tab:
            fail("move_failed", "moved, then failed")
        if st["move_fails"] == "out_hang" and new_tab:  # moved; the answer never comes (the test signals us)
            save()
            open(st["hang_marker"], "w").write("moved")
            time.sleep(60)
        res = {"changed": True, "pane": {"pane_id": pane, "terminal_id": st["panes"][pane], "tab_id": dest}}
        if new_tab:
            res["created_tab"] = {"tab_id": dest}
        out({"move_result": res})
    elif cmd == ["pane", "close"]:
        st["panes"].pop(args[2], None)
        st["agents"] = [a for a in st["agents"] if a["pane_id"] != args[2]]
        for t_ in list(st["tabs"]):
            rest = remove(st["tabs"][t_], args[2])
            if rest is None:
                del st["tabs"][t_]
            else:
                st["tabs"][t_] = rest
        out({"type": "ok"})
    elif cmd == ["pane", "split"] and st["split_returns"] and st["split_returns"][0] is not None:
        pid = st["split_returns"].pop(0)  # scenario: the split "returns" an existing pane
        out({"pane": {"pane_id": pid, "terminal_id": st["panes"][pid]}})
    elif cmd == ["pane", "split"]:
        idx = st["nsplit"]
        st["nsplit"] += 1
        if st["split_returns"]:
            st["split_returns"].pop(0)
        if idx in st["split_fails"]:
            fail("split_failed", "simulated")
        st["next"] += 1
        pid, tid = "w9:p%d" % st["next"], "term_%d" % st["next"]
        st["panes"][pid] = tid
        target = args[args.index("--pane") + 1]
        ratio = float(args[args.index("--ratio") + 1]) if "--ratio" in args else 0.5
        ratio = st["ratio_override"].get(str(idx), ratio)
        t_ = tab_of(target)
        if t_ in st["tabs"]:
            st["tabs"][t_] = insert_beside(st["tabs"][t_], target, pid, args[args.index("--direction") + 1], ratio)
        out({"pane": {"pane_id": pid, "terminal_id": tid}})
    elif cmd == ["agent", "start"]:
        name = args[2]
        pane = args[args.index("--pane") + 1]
        if name in st["start_fail_names"]:
            fail("agent_start_failed", "simulated")
        if name in ("mml-reviewer", "mml-reviewer2", "mml-reviewer3"):
            sc = st[{"mml-reviewer": "start_failures", "mml-reviewer2": "start_failures2", "mml-reviewer3": "start_failures3"}[name]]
            sc = sc.pop(0) if sc else None
            if sc:
                if sc.get("stale"):
                    st["agents"] = [a for a in st["agents"] if a["pane_id"] != pane]
                    st["agents"].append({"name": name, "pane_id": pane,
                                         "terminal_id": st["panes"][pane]})
                if sc["code"] == "agent_name_taken":
                    holder = sc.get("holder")
                    if holder == "other":
                        st["agents"] = [a for a in st["agents"] if a["name"] != "mml-reviewer"]
                        st["agents"].append({"name": "mml-reviewer", "pane_id": "w9:p999",
                                             "terminal_id": "term_999"})
                fail(sc["code"])
        for a in st["agents"]:
            if a["name"] == name:
                fail("agent_name_taken", "already used")
        st["agents"] = [a for a in st["agents"] if a["pane_id"] != pane]
        st["agents"].append({"name": name, "pane_id": pane, "terminal_id": st["panes"][pane],
                             "terminal_title_stripped": "Codex"})
        out({"agent": {"name": name}})
    elif cmd == ["agent", "prompt"]:
        if args[2] in st["brief_fail_names"]:
            fail("agent_prompt_timeout", "simulated")
        if args[2] == "mml-reviewer" and "/rename" in args[3]:
            sc = st["prompt_failures"].pop(0) if st["prompt_failures"] else None
            if sc:
                fail(sc["code"])  # the dead process's registration stays as it was
        if args[2] == "mml-reviewer" and "/rename" not in args[3]:
            sc = st["brief_failures"].pop(0) if st["brief_failures"] else None
            if sc:
                pane = [p for p, t in st["panes"].items() if t != "term_1" and p not in ("w9:p999", "w9:p50")][-1]
                if sc.get("vanish"):
                    st["agents"] = [a for a in st["agents"] if a["name"] != "mml-reviewer"]
                if sc.get("holder") == "other":
                    st["agents"].append({"name": "mml-reviewer", "pane_id": "w9:p999",
                                         "terminal_id": "term_999"})
                if sc.get("swap_terminal"):  # pane id reused by a different terminal
                    st["panes"][pane] = "term_swapped"
                if sc.get("pane_gone"):
                    st["panes"].pop(pane)
                if sc.get("agent_on_pane"):
                    st["agents"].append({"name": "other-agent", "pane_id": pane,
                                         "terminal_id": st["panes"][pane]})
                if sc.get("list_mode"):  # what `agent list` answers from now on
                    st["list_mode"], st["list_pane"] = sc["list_mode"], pane
                if sc.get("pane_get_mode"):  # what `pane get <reviewer pane>` answers from now on
                    st["pane_get_mode"], st["pane_get_pane"] = sc["pane_get_mode"], pane
                fail(sc["code"])
        a = by_target(args[2])
        if a and args[3].startswith("/rename "):  # the title shows what /rename set, unless told to ignore it
            if st["rename_ignore"].get(args[2], 0) > 0:
                st["rename_ignore"][args[2]] -= 1
            else:
                a["terminal_title_stripped"] = args[3][len("/rename "):] + " | MML1"
        out({"ok": True})
    else:
        fail("stub_unhandled", " ".join(args))
    '''
).lstrip()


WORKTREES = {"coder2": ("MML1-decomp", "decomp"), "coder3": ("MML1-lane3", "lane3"), "coder4": ("MML1-lane4", "lane4")}


def make_worktree(tmp_path, kind, which="coder2"):
    """The project dir (a real git repo, `main`, made on first use) and, per `kind`, the worktree of coder `which`
    at $HOME/MML1-decomp (branch decomp), $HOME/MML1-lane3 (branch lane3) or $HOME/MML1-lane4 (branch lane4)."""
    main = tmp_path / "main"
    git = ["git", "-c", "user.name=t", "-c", "user.email=t@t", "-C"]

    def run(where, *argv):
        subprocess.run([*git, str(where), *argv], check=True, capture_output=True)

    if not main.exists():
        main.mkdir()
        run(main, "init", "-q", "-b", "master")
        run(main, "commit", "-q", "--allow-empty", "--no-verify", "-m", "x")
    dirname, branch = WORKTREES[which]
    wt = tmp_path / dirname
    if kind == "ok":
        run(main, "worktree", "add", "-q", str(wt), "-b", branch)
    elif kind == "wrong_branch":
        run(main, "worktree", "add", "-q", str(wt), "-b", "other")
    elif kind == "not_worktree":  # a repository of its own
        wt.mkdir()
        run(wt, "init", "-q", "-b", branch)
        run(wt, "commit", "-q", "--allow-empty", "--no-verify", "-m", "y")
    return main, wt


def run_team(tmp_path, start_failures=(), prompt_failures=(), brief_failures=(), other_holder=False, automater=None,
             resize_fails=False, resize_noop=False, orphans=(), own_name="",
             automater_below=True, env_extra=None, split_returns=(), agent_get_modes=None,
             bad_origin=False, ratio_override=None, move_fails=None, move_noop=None, third_pane=False,
             coder2=None, coder3=None, coder4=None, reviewer2=False, start_failures2=(), start_fail_names=(), split_fails=(), extra_agents=(), brief_fail_names=(),
             get_fails_after_move=(), signal_on_move=False, reuse_after_move=None, cache_files=None,
             get_fail_n=-1, clear_failures=(), rename_ignore=None, reviewer3=False, start_failures3=(),
             automater_unnamed=None, extra_in_tab=False, extra_unnamed=(), name_on_get=None, pane_get_fails=(),
             agent_fields=None, pane_fields=None):
    stub_dir = tmp_path / "bin"
    stub_dir.mkdir()
    stub = stub_dir / "herdr"
    stub.write_text(STUB)
    stub.chmod(0o755)
    state = tmp_path / "state.json"
    agents = [{"name": own_name, "pane_id": "w9:p1", "terminal_id": "term_1"}]
    panes = {"w9:p1": "term_1", "w9:p999": "term_999"}
    tabs = {"w9:t1": "w9:p1"}
    if other_holder:
        agents.append({"name": "mml-reviewer", "pane_id": "w9:p999", "terminal_id": "term_999"})
    if automater:
        panes["w9:p50"] = "term_50"
        if automater_unnamed:  # the automater lost its agent name: still an agent pane, titled `automater_unnamed`
            agents.append({"name": "", "pane_id": "w9:p50", "terminal_id": "term_50", "unnamed_listed": True,
                           "terminal_title_stripped": automater_unnamed})
        else:
            agents.append({"name": "mml-automater", "pane_id": "w9:p50", "terminal_id": "term_50"})
        if automater == "same":
            tabs["w9:t1"] = {"d": "down" if automater_below else "right", "r": 0.5, "a": "w9:p1", "b": "w9:p50"}
        else:
            tabs["w9:t2"] = "w9:p50"
    if third_pane:
        panes["w9:p60"] = "term_60"
        tabs["w9:t1"] = {"d": "right", "r": 0.5, "a": tabs["w9:t1"], "b": "w9:p60"}
    for name, pane in extra_agents:  # existing agents on panes the stub already knows (e.g. a live coder2)
        panes[pane] = "term_" + pane.split("p")[-1]
        agents.append({"name": name, "pane_id": pane, "terminal_id": panes[pane]})
        if extra_in_tab:  # ... sitting in our tab, right of everything (a stale worker pane of a previous run)
            tabs["w9:t1"] = {"d": "right", "r": 0.5, "a": tabs["w9:t1"], "b": pane}
    for pane, title in extra_unnamed:  # unnamed agent panes in our tab, with this session title
        panes[pane] = "term_" + pane.split("p")[-1]
        agents.append({"name": "", "pane_id": pane, "terminal_id": panes[pane], "unnamed_listed": True,
                       "terminal_title_stripped": title})
        tabs["w9:t1"] = {"d": "right", "r": 0.5, "a": tabs["w9:t1"], "b": pane}
    if orphans:
        cache = tmp_path / "cache"
        cache.mkdir()
        (cache / "mml-team.panes").write_text("".join(f"{r} {p} {t}\n" for r, p, t in orphans))
    for fname, content in (cache_files or {}).items():  # extra files in the cache dir (other teams' state)
        (tmp_path / "cache").mkdir(exist_ok=True)
        (tmp_path / "cache" / fname).write_text(content)
    project = tmp_path
    if coder2:
        project, _ = make_worktree(tmp_path, coder2, "coder2")
    if coder3:
        project, _ = make_worktree(tmp_path, coder3, "coder3")
    if coder4:
        project, _ = make_worktree(tmp_path, coder4, "coder4")
    state.write_text(json.dumps({
        "calls": [], "next": 10, "next_tab": len(tabs), "nsplit": 0, "panes": panes, "pane_tab": {}, "tabs": tabs,
        "agents": agents, "resize_fails": resize_fails, "split_returns": list(split_returns),
        "resize_noop": resize_noop, "agent_get_modes": agent_get_modes or {}, "bad_origin": bad_origin,
        "ratio_override": {str(k): v for k, v in (ratio_override or {}).items()},
        "get_fails_after_move": list(get_fails_after_move), "hang_marker": str(tmp_path / "hang.marker"),
        "reuse_after_move": reuse_after_move, "get_fail_n": get_fail_n, "move_fails": move_fails, "move_noop": move_noop, "start_fail_names": list(start_fail_names),
        "brief_fail_names": list(brief_fail_names),
        "split_fails": list(split_fails),
        "start_failures": list(start_failures), "start_failures2": list(start_failures2), "start_failures3": list(start_failures3), "prompt_failures": list(prompt_failures),
        "brief_failures": list(brief_failures), "clear_failures": list(clear_failures),
        "rename_ignore": dict(rename_ignore or {}), "name_on_get": dict(name_on_get or {}),
        "pane_get_fails": list(pane_get_fails), "agent_fields": dict(agent_fields or {}),
        "pane_fields": dict(pane_fields or {}),
    }))
    env = {
        "PATH": f"{stub_dir}:{os.environ['PATH']}",
        "HOME": str(tmp_path),
        "XDG_CACHE_HOME": str(tmp_path / "cache"),
        "HERDR_ENV": "1",
        "HERDR_PANE_ID": "w9:p1",
        "CLAUDE_PROJECT_DIR": str(project),
        "STUB_STATE": str(state),
        "MML_TEAM_TITLE_SLEEP": "0",
    }
    if not reviewer2:
        env["MML_REVIEWER2"] = "0"
    if not reviewer3:
        env["MML_REVIEWER3"] = "0"
    if env_extra:
        env.update(env_extra)
    if signal_on_move:  # SIGTERM the whole group while the park's move is awaiting its answer
        child = subprocess.Popen(["bash", str(TEAM_SH)], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                 text=True, start_new_session=True)
        marker = tmp_path / "hang.marker"
        for _ in range(300):
            if marker.exists():
                break
            time.sleep(0.1)
        os.killpg(child.pid, signal.SIGTERM)
        stdout, stderr = child.communicate(timeout=60)
        proc = subprocess.CompletedProcess(child.args, child.returncode, stdout, stderr)
    else:
        proc = subprocess.run(["bash", str(TEAM_SH)], env=env, capture_output=True, text=True, timeout=60)
    return proc, json.loads(state.read_text())


def starts(st):
    return [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer"]]


def clears(st):
    return [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "--clear" in c]


def test_happy_path(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    assert len(starts(st)) == 1 and not clears(st)


def test_name_taken_by_own_pane_recovers_in_step_5(tmp_path):
    # The real incident: start ok, /rename hits agent_not_running, restart is refused because the
    # dead Codex's registration still holds the name on our own pane.
    proc, st = run_team(
        tmp_path,
        start_failures=[None, {"code": "agent_name_taken", "holder": None, "stale": True}],
        prompt_failures=[{"code": "agent_not_running"}],
    )
    assert proc.returncode == 0, proc.stderr
    assert "clearing it and retrying" in proc.stderr
    assert len(starts(st)) == 3
    (clear,) = clears(st)
    reviewer_pane = clear[2]
    assert reviewer_pane != "w9:p999"
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == reviewer_pane for a in st["agents"])


def test_name_taken_by_own_pane_recovers_in_step_4(tmp_path):
    proc, st = run_team(
        tmp_path, start_failures=[{"code": "agent_name_taken", "holder": None, "stale": True}]
    )
    assert proc.returncode == 0, proc.stderr
    assert len(starts(st)) == 2 and len(clears(st)) == 1


def test_name_taken_by_other_pane_is_fatal(tmp_path):
    proc, st = run_team(
        tmp_path,
        start_failures=[{"code": "agent_name_taken", "holder": "other", "stale": False}],
    )
    assert proc.returncode != 0
    assert "FAILED: herdr agent start mml-reviewer" in proc.stderr and "agent_name_taken" in proc.stderr
    assert len(starts(st)) == 1
    assert not clears(st)
    # The other pane's registration is untouched.
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == "w9:p999" for a in st["agents"])


def test_name_taken_by_own_pane_is_bounded(tmp_path):
    stale = {"code": "agent_name_taken", "holder": None, "stale": True}
    proc, st = run_team(tmp_path, start_failures=[stale] * 5)
    assert proc.returncode != 0
    assert len(starts(st)) == 3  # REVIEWER_START_ATTEMPTS
    assert len(clears(st)) == 2  # never clears on the last attempt


def test_agent_not_running_still_retries(tmp_path):
    proc, st = run_team(tmp_path, start_failures=[{"code": "agent_not_running"}])
    assert proc.returncode == 0, proc.stderr
    assert len(starts(st)) == 2 and not clears(st)
    assert "likely a Codex self-update" in proc.stderr


def test_agent_not_running_is_bounded(tmp_path):
    proc, st = run_team(tmp_path, start_failures=[{"code": "agent_not_running"}] * 5)
    assert proc.returncode != 0
    assert len(starts(st)) == 3


@pytest.mark.parametrize("code", ["agent_start_failed", "permission_denied"])
def test_other_errors_are_fatal(tmp_path, code):
    proc, st = run_team(tmp_path, start_failures=[{"code": code}])
    assert proc.returncode != 0
    assert len(starts(st)) == 1 and not clears(st)


def prompts(st, kind):
    """`agent prompt mml-reviewer` calls: kind "rename" (/rename) or "brief"."""
    return [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer"]
            and (("/rename" in c[3]) == (kind == "rename"))]


GONE = {"code": "agent_not_found", "vanish": True}  # Codex exited and its registration went with it


def test_brief_agent_not_found_restarts_in_the_same_pane_and_rebriefs(tmp_path):
    # The incident of 2026-10-01: start and /rename fine, Codex exits, the brief gets agent_not_found.
    proc, st = run_team(tmp_path, brief_failures=[GONE])
    assert proc.returncode == 0, proc.stderr
    assert "exited before its brief" in proc.stderr and "mml-reviewer briefed" in proc.stderr
    first, second = starts(st)
    assert opt(first, "--pane") == opt(second, "--pane")  # same pane, no new split
    assert len(splits_of(st)) == 2 and not closes(st)
    assert len(prompts(st, "rename")) == 2 and len(prompts(st, "brief")) == 2
    assert not clears(st)
    # order: start, /rename, brief (fails), start, /rename, brief
    seq = [("start" if c[:2] == ["agent", "start"] else "rename" if "/rename" in c[3] else "brief")
           for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer"]
           or c[:3] == ["agent", "prompt", "mml-reviewer"]]
    assert seq == ["start", "rename", "brief", "start", "rename", "brief"]
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == opt(second, "--pane") for a in st["agents"])


def test_brief_agent_not_found_with_name_held_by_another_pane_dies_without_retry(tmp_path):
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, "holder": "other"}])
    assert proc.returncode != 0
    assert "FAILED: herdr agent prompt mml-reviewer (brief)" in proc.stderr and "agent_not_found" in proc.stderr
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1
    assert not clears(st)
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == "w9:p999" for a in st["agents"])
    assert "w9:p999" not in closes(st)  # the other pane is not ours to close


def test_brief_agent_not_found_with_another_agent_on_our_pane_dies_without_retry(tmp_path):
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, "agent_on_pane": True}])
    assert proc.returncode != 0
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1


@pytest.mark.parametrize("scenario", ["swap_terminal", "pane_gone"])
def test_brief_agent_not_found_with_our_pane_not_confirmed_dies_without_retry(tmp_path, scenario):
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, scenario: True}])
    assert proc.returncode != 0
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1


MALFORMED_LISTS = ["empty_object", "null_entry", "string_entry", "no_pane_id", "empty_pane_id", "number_pane_id",
                   "number_name", "null_name", "missing_agents", "agents_object", "agents_null", "invalid_json",
                   "fail"]


STALE = {"code": "agent_name_taken", "holder": None, "stale": True}
CLEAR_GONE = {"code": "agent_not_found", "vanish": True}


def test_clear_agent_not_found_with_the_name_now_free_continues(tmp_path):
    # 2026-10-06 02:22: start refused (name held by our dead pane), the clear finds nothing to clear
    proc, st = run_team(tmp_path, start_failures=[STALE], clear_failures=[CLEAR_GONE])
    assert proc.returncode == 0, proc.stderr
    assert "nobody holds mml-reviewer; the stale name is already gone, continuing" in proc.stderr
    assert len(starts(st)) == 2 and len(clears(st)) == 1


def test_clear_agent_not_found_with_the_name_still_ours_retries_the_clear(tmp_path):
    proc, st = run_team(tmp_path, start_failures=[STALE], clear_failures=[{"code": "agent_not_found"}])
    assert proc.returncode == 0, proc.stderr
    assert "still held by our own pane; retrying the clear" in proc.stderr
    assert len(starts(st)) == 3 and len(clears(st)) == 2


def test_clear_agent_not_found_with_the_name_still_ours_is_bounded(tmp_path):
    proc, st = run_team(tmp_path, start_failures=[STALE] * 5, clear_failures=[{"code": "agent_not_found"}] * 5)
    assert proc.returncode != 0
    assert len(starts(st)) == 3 and len(clears(st)) == 2


def test_clear_agent_not_found_with_the_name_now_held_by_another_pane_dies(tmp_path):
    proc, st = run_team(tmp_path, start_failures=[STALE],
                        clear_failures=[{"code": "agent_not_found", "holder": "other"}])
    assert proc.returncode != 0
    assert "now held by another pane; not continuing" in proc.stderr
    assert "FAILED: herdr agent rename" in proc.stderr
    assert len(starts(st)) == 1 and len(clears(st)) == 1
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == "w9:p999" for a in st["agents"])


@pytest.mark.parametrize("mode", MALFORMED_LISTS)
def test_clear_agent_not_found_with_unusable_agent_list_dies(tmp_path, mode):
    proc, st = run_team(tmp_path, start_failures=[STALE],
                        clear_failures=[{**CLEAR_GONE, "list_mode": mode}])
    assert proc.returncode != 0
    assert "agent list is unusable" in proc.stderr
    assert len(starts(st)) == 1 and len(clears(st)) == 1


@pytest.mark.parametrize("code", ["internal_error", "permission_denied", "agent_not_running"])
def test_clear_other_errors_die(tmp_path, code):
    proc, st = run_team(tmp_path, start_failures=[STALE], clear_failures=[{"code": code, "vanish": True}])
    assert proc.returncode != 0
    assert "FAILED: herdr agent rename" in proc.stderr and code in proc.stderr
    assert len(starts(st)) == 1 and len(clears(st)) == 1


@pytest.mark.parametrize("mode", MALFORMED_LISTS)
def test_brief_agent_not_found_with_unusable_agent_list_dies_without_retry(tmp_path, mode):
    # any malformed entry makes the whole lookup ambiguous: not vacant, no restart
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, "list_mode": mode}])
    assert proc.returncode != 0
    assert "FAILED: herdr agent prompt mml-reviewer (brief)" in proc.stderr
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1
    assert not clears(st)


@pytest.mark.parametrize("mode", ["no_pane", "pane_null", "pane_string", "no_terminal_id", "no_pane_id",
                                  "number_terminal_id", "invalid_json", "fail"])
def test_brief_agent_not_found_with_unusable_pane_get_dies_without_retry(tmp_path, mode):
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, "pane_get_mode": mode}])
    assert proc.returncode != 0
    assert "FAILED: herdr agent prompt mml-reviewer (brief)" in proc.stderr
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1
    assert not clears(st)


@pytest.mark.parametrize("mode", ["empty", "unnamed_other"])
def test_brief_agent_not_found_with_wellformed_list_stays_recoverable(tmp_path, mode):
    # an empty array, or an unnamed agent (herdr omits `name`) on another pane, is a valid "vacant"
    proc, st = run_team(tmp_path, brief_failures=[{**GONE, "list_mode": mode}])
    assert proc.returncode == 0, proc.stderr
    assert len(starts(st)) == 2 and len(prompts(st, "brief")) == 2


def test_brief_agent_not_running_also_restarts(tmp_path):
    # the registration lingers (the stub keeps it), so the restart is refused with agent_name_taken
    # held by our own pane: cleared once, then started
    proc, st = run_team(tmp_path, brief_failures=[{"code": "agent_not_running"}])
    assert proc.returncode == 0, proc.stderr
    assert len(starts(st)) == 3 and len(clears(st)) == 1 and len(prompts(st, "brief")) == 2


def test_brief_failing_on_every_attempt_dies_after_the_bound_and_closes_only_our_panes(tmp_path):
    proc, st = run_team(tmp_path, automater="same", brief_failures=[GONE] * 5)
    assert proc.returncode != 0
    assert len(prompts(st, "brief")) == 3  # REVIEWER_START_ATTEMPTS
    assert len(starts(st)) == 3  # the initial start + one restart per retry
    assert "FAILED: herdr agent prompt mml-reviewer (brief)" in proc.stderr
    assert "cleanup: run failed" in proc.stderr
    created = {opt(c, "--pane") for c in starts(st)} | {opt(c, "--pane") for c in st["calls"]
                                                         if c[:3] == ["agent", "start", "mml-coder"]}
    assert set(closes(st)) == created and len(created) == 2
    assert not {"w9:p1", "w9:p50", "w9:p999"} & set(closes(st))


def test_brief_non_qualifying_error_dies_at_once(tmp_path):
    proc, st = run_team(tmp_path, brief_failures=[{"code": "agent_prompt_timeout"}])
    assert proc.returncode != 0
    assert "FAILED: herdr agent prompt mml-reviewer (brief)" in proc.stderr
    assert len(starts(st)) == 1 and len(prompts(st, "brief")) == 1


def splits_of(st):
    return [c for c in st["calls"] if c[:2] == ["pane", "split"]]


def opt(call, flag):
    return call[call.index(flag) + 1]


def closes(st):
    return [c[2] for c in st["calls"] if c[:2] == ["pane", "close"]]


def moves_and_splits(st):
    return [c for c in st["calls"] if c[:2] in (["pane", "move"], ["pane", "split"])]


def shape(node):
    """A tab's tree as nested tuples: (direction, ratio, first, second), a pane id for a leaf."""
    if isinstance(node, str):
        return node
    return (node["d"], round(node["r"], 4), shape(node["a"]), shape(node["b"]))


def tab_shape(st, tab="w9:t1"):
    return shape(st["tabs"][tab])


def resizes(st):
    return [c for c in st["calls"] if c[:2] == ["pane", "resize"]]


# The grid: the orchestrator's column, then one column per lane (see lane_layout below). The tops of the columns are
# created first (the first splits the orchestrator's pane, each next one the previous top), then the second pane of
# each column: with 2 workers p11 coder, p12 reviewer; with a third (one more lane, alone) p11 coder, p12 that worker,
# p13 the reviewer under the coder.
COLUMN2 = ("down", 0.5, "w9:p11", "w9:p12")                                   # coder over reviewer
GRID3 = ("right", 0.5, ("down", 0.5, "w9:p11", "w9:p13"), "w9:p12")           # coder/reviewer | one more worker, alone
LEFT = ("down", 0.5, "w9:p1", "w9:p50")                                       # orchestrator over automater


# The lane layout (docs/team.md "Current setup"): one column per lane, the lane's coder with its reviewer under it
# (coder|reviewer, coder2|reviewer2, coder3|reviewer3, then coder4 alone); a lane with one member leaves it alone in its
# column, full height; a lane with neither is dropped. The column tops are created first (p11, p12, ... in column order),
# then the bottoms. `lane_layout` is the expected tree and the pane of each role, for the workers present.
def lane_layout(left, coder2=False, coder3=False, coder4=False, reviewer2=False, reviewer3=False):
    lanes = [("coder", "reviewer"), ("coder2" if coder2 else None, "reviewer2" if reviewer2 else None),
             ("coder3" if coder3 else None, "reviewer3" if reviewer3 else None), ("coder4" if coder4 else None, None)]
    lanes = [[m for m in lane if m] for lane in lanes]
    lanes = [lane for lane in lanes if lane]
    panes, nxt = {}, 11
    for lane in lanes:
        panes[lane[0]] = "w9:p%d" % nxt
        nxt += 1
    for lane in lanes:
        if len(lane) == 2:
            panes[lane[1]] = "w9:p%d" % nxt
            nxt += 1
    cols = [panes[lane[0]] if len(lane) == 1 else ("down", 0.5, panes[lane[0]], panes[lane[1]]) for lane in lanes]

    def chain(nodes):
        return nodes[0] if len(nodes) == 1 else ("right", round(1 / len(nodes), 4), nodes[0], chain(nodes[1:]))

    return ("right", round(1 / (len(cols) + 1), 4), left, chain(cols)), panes


# the full default team: orchestrator/automater | coder/reviewer | coder2/reviewer2 | coder3/reviewer3
FULL = dict(coder2=True, coder3=True, reviewer2=True, reviewer3=True)
FULL_TREE, FULL_PANES = lane_layout(LEFT, **FULL)


def test_automater_in_our_tab_is_parked_while_the_column_is_split_off_and_put_back_below(tmp_path):
    proc, st = run_team(tmp_path, automater="same")
    assert proc.returncode == 0, proc.stderr
    out_, coder, reviewer, back = moves_and_splits(st)
    assert out_[:3] == ["pane", "move", "w9:p50"] and "--new-tab" in out_ and "--no-focus" in out_
    assert "--tab-label" not in out_  # herdr refuses it with --new-tab
    assert opt(coder, "--pane") == "w9:p1" and opt(coder, "--direction") == "right" and opt(coder, "--ratio") == "0.5"
    assert opt(reviewer, "--pane") == "w9:p11" and opt(reviewer, "--direction") == "down" and opt(reviewer, "--ratio") == "0.5"
    assert back[:3] == ["pane", "move", "w9:p50"]
    assert (opt(back, "--tab"), opt(back, "--target-pane"), opt(back, "--split"), opt(back, "--ratio")) \
        == ("w9:t1", "w9:p1", "down", "0.5")
    # the root split is right: orchestrator over automater on the left, coder over reviewer on the right
    assert list(st["tabs"]) == ["w9:t1"]
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not resizes(st)
    assert "w9:p50" not in closes(st)
    assert any(a["name"] == "mml-automater" and a["pane_id"] == "w9:p50" for a in st["agents"])
    # parked only for the splits: the agents are started after the automater is back
    calls = st["calls"]
    assert calls.index(back) < min(i for i, c in enumerate(calls) if c[:2] == ["agent", "start"])
    # the automater is never recorded as ours
    state_file = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-automater" not in state_file and "w9:p50" not in state_file


def test_automater_absent_builds_the_worker_column_right_of_the_orchestrator(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = moves_and_splits(st)
    assert opt(coder, "--pane") == "w9:p1" and opt(coder, "--direction") == "right" and opt(coder, "--ratio") == "0.5"
    assert opt(reviewer, "--pane") == "w9:p11" and opt(reviewer, "--direction") == "down" and opt(reviewer, "--ratio") == "0.5"
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert not resizes(st)


def test_automater_in_other_tab_is_left_alone(tmp_path):
    proc, st = run_team(tmp_path, automater="other")
    assert proc.returncode == 0, proc.stderr
    assert [c[:2] for c in moves_and_splits(st)] == [["pane", "split"]] * 2
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert st["tabs"]["w9:t2"] == "w9:p50"
    assert "w9:p50" not in closes(st)
    assert "building the layout without it" in proc.stderr


@pytest.mark.parametrize("kind", ["third_pane", "beside"])
def test_automater_not_alone_below_us_is_not_moved(tmp_path, kind):
    proc, st = run_team(tmp_path, automater="same", third_pane=kind == "third_pane", automater_below=kind != "beside")
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-automater is not alone below the orchestrator" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "move"]]
    coder, reviewer = moves_and_splits(st)
    assert opt(coder, "--pane") == "w9:p1"  # the column is split off the orchestrator, beside the automater
    assert "w9:p50" in leaves_of(st["tabs"]["w9:t1"]) and "w9:p50" not in closes(st)


def leaves_of(node):
    return [node] if isinstance(node, str) else leaves_of(node["a"]) + leaves_of(node["b"])


def test_a_move_that_fails_leaves_the_automater_in_place(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_fails="out")
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not park mml-automater" in proc.stderr
    assert len([c for c in st["calls"] if c[:2] == ["pane", "move"]]) == 1  # nothing to put back
    # the worker column hangs off the orchestrator's half of the top row; the automater is untouched
    assert tab_shape(st) == ("down", 0.5, ("right", 0.5, "w9:p1", COLUMN2), "w9:p50")
    assert not resizes(st)
    assert any(a["name"] == "mml-coder" for a in st["agents"]) and "w9:p50" not in closes(st)


def test_a_move_that_answers_changed_false_counts_as_failed(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_noop="out")
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not park mml-automater" in proc.stderr
    assert tab_shape(st) == ("down", 0.5, ("right", 0.5, "w9:p1", COLUMN2), "w9:p50")


def test_a_failed_move_that_did_move_the_automater_is_put_back(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_fails="out_moved")
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not park mml-automater" in proc.stderr and "did move it; it will be put back" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2) and list(st["tabs"]) == ["w9:t1"]


def test_a_park_whose_answer_is_lost_and_lookup_fails_only_briefly_is_put_back_once_confirmed(tmp_path):
    # the move happened, its answer was an error, and the first lookups fail: the restoration (recorded before the
    # move) waits for a confirmed terminal identity, then moves
    proc, st = run_team(tmp_path, automater="same", move_fails="out_moved", get_fails_after_move=["w9:p50"],
                        get_fail_n=7)
    assert proc.returncode == 0, proc.stderr
    assert "could not confirm where mml-automater is" in proc.stderr
    backs = [c for c in st["calls"] if c[:2] == ["pane", "move"] and "--target-pane" in c]
    assert len(backs) == 1
    assert "mml-automater is back in tab w9:t1" in proc.stderr and "ERROR" not in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2) and list(st["tabs"]) == ["w9:t1"]


def test_an_automater_that_cannot_be_identified_is_not_moved_and_is_an_error(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_fails="out_moved", get_fails_after_move=["w9:p50"])
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "move"] and "--target-pane" in c]  # nothing moved back
    assert "ERROR: mml-automater may be STILL PARKED" in proc.stderr and "is back in tab" not in proc.stderr
    assert "--tab w9:t1 --target-pane w9:p1 --split down --ratio 0.5" in proc.stderr
    assert st["tabs"]["w9:t2"] == "w9:p50"


def test_a_reused_pane_id_with_failing_lookups_is_not_moved(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_fails="out_moved", reuse_after_move="other",
                        agent_get_modes={"mml-automater": "fail_other"}, get_fails_after_move=["w9:p50"])
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "move"] and "--target-pane" in c]
    assert "ERROR" in proc.stderr and "is back in tab" not in proc.stderr and "nothing to put back" not in proc.stderr
    assert st["tabs"]["w9:t2"] == "w9:p51" and st["panes"]["w9:p50"] == "term_77"
    assert "w9:p50" not in closes(st)


def test_an_interrupt_during_the_park_move_puts_the_automater_back(tmp_path):
    proc, st = run_team(tmp_path, automater="same", move_fails="out_hang", signal_on_move=True)
    assert proc.returncode == 143, proc.stderr
    assert "mml-automater is back in tab w9:t1" in proc.stderr
    assert tab_shape(st) == LEFT and list(st["tabs"]) == ["w9:t1"]
    assert "w9:p50" not in closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["pane", "split"]]  # it never got further than the park


@pytest.mark.parametrize("how", [{"move_fails": "back"}, {"move_noop": "back"}])
def test_an_automater_that_cannot_be_put_back_stays_in_its_tab_and_is_logged_loudly(tmp_path, how):
    proc, st = run_team(tmp_path, automater="same", **how)
    assert proc.returncode == 0, proc.stderr  # layout is cosmetic: the team is built regardless
    backs = [c for c in st["calls"] if c[:2] == ["pane", "move"] and "--target-pane" in c]
    assert len(backs) == 3  # AUTOMATER_RESTORE_ATTEMPTS, and the EXIT trap does not repeat them
    assert "ERROR: mml-automater (pane w9:p50) is STILL PARKED" in proc.stderr
    assert "herdr pane move w9:p50 --tab w9:t1 --target-pane w9:p1 --split down --ratio 0.5" in proc.stderr
    assert st["tabs"]["w9:t2"] == "w9:p50" and "w9:p50" not in closes(st)
    assert any(a["name"] == "mml-automater" and a["pane_id"] == "w9:p50" for a in st["agents"])
    assert any(a["name"] == "mml-reviewer" for a in st["agents"])


def test_a_failure_between_the_park_and_the_put_back_returns_the_automater(tmp_path):
    # the second split (the reviewer's) fails while the automater is out of the tab: the EXIT trap puts it back
    # first, then closes what the run created
    proc, st = run_team(tmp_path, automater="same", split_fails=[1])
    assert proc.returncode != 0
    assert "FAILED: herdr pane split (reviewer)" in proc.stderr
    assert "mml-automater is back in tab w9:t1" in proc.stderr
    assert tab_shape(st) == LEFT and list(st["tabs"]) == ["w9:t1"]
    assert closes(st) == ["w9:p11"]
    calls = st["calls"]
    back = next(c for c in calls if c[:2] == ["pane", "move"] and "--target-pane" in c)
    assert calls.index(back) < calls.index(["pane", "close", "w9:p11"])
    assert any(a["name"] == "mml-automater" for a in st["agents"])


def test_a_failure_after_the_put_back_leaves_the_automater_below_us(tmp_path):
    proc, st = run_team(tmp_path, automater="same", start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert len([c for c in st["calls"] if c[:2] == ["pane", "move"] and "--target-pane" in c]) == 1
    assert tab_shape(st) == LEFT and "w9:p50" not in closes(st)


# (ratios the stub "stores" for the splits, expected resize pane, direction, amount); the stub's split indexes are
# 0 = coder (right of the orchestrator), 1 = the next worker, 2 = the last one, "move" = the automater put back
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.3}, "w9:p1", "right", 0.2),          # root split: orchestrator column too narrow
    ({0: 0.7}, "w9:p1", "left", 0.2),           # root split: too wide
    ({1: 0.7}, "w9:p11", "up", 0.2),            # coder over reviewer: coder too tall
    ({1: 0.25}, "w9:p11", "down", 0.25),        # coder too short
    ({"move": 0.3}, "w9:p1", "down", 0.2),      # orchestrator over automater: orchestrator too short
])
def test_off_ratio_is_resized(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, automater="same", ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount)
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)  # only the targeted split moved
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_several_off_splits_are_each_corrected(tmp_path):
    proc, st = run_team(tmp_path, automater="same", ratio_override={0: 0.4, 1: 0.65, "move": 0.3})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 3
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert "WARN: layout" not in proc.stderr


def test_resize_that_changes_nothing_is_bounded_then_warns(tmp_path):
    proc, st = run_team(tmp_path, automater="same", ratio_override={0: 0.25}, resize_noop=True)
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 8  # LAYOUT_PASSES
    assert "WARN: layout: splits are still off their expected ratios after 8 passes" in proc.stderr
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


def test_split_with_no_pane_at_its_origin_warns_and_does_not_resize(tmp_path):
    proc, st = run_team(tmp_path, automater="same", ratio_override={0: 0.25}, bad_origin=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: split split_0 is off its expected ratio but no pane sits at its origin" in proc.stderr
    assert not resizes(st)


def test_ratio_within_tolerance_is_left_alone(tmp_path):
    proc, st = run_team(tmp_path, automater="same", ratio_override={0: 0.505, 1: 0.49})
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st)


def test_resize_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, automater="same", ratio_override={0: 0.25}, resize_fails=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: herdr pane resize failed" in proc.stderr
    assert len(resizes(st)) == 1
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


# ---- coder2

def test_coder2_gets_a_column_of_its_own_and_its_worktree(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok")
    assert proc.returncode == 0, proc.stderr
    wt = str(tmp_path / "MML1-decomp")
    coder, coder2, reviewer = splits_of(st)  # the column tops first: coder, coder2; then the reviewer under the coder
    assert (opt(coder, "--pane"), opt(coder, "--direction"), opt(coder, "--ratio")) == ("w9:p1", "right", "0.3333")
    assert opt(coder, "--cwd") == str(tmp_path / "main") and opt(coder, "--env") == "MML_ROLE=coder"
    assert (opt(coder2, "--pane"), opt(coder2, "--direction"), opt(coder2, "--ratio")) == ("w9:p11", "right", "0.5")
    assert opt(coder2, "--cwd") == wt and opt(coder2, "--env") == "MML_ROLE=coder"  # hint only; the name is what counts
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction"), opt(reviewer, "--ratio")) == ("w9:p11", "down", "0.5")
    assert opt(reviewer, "--cwd") == str(tmp_path / "main") and opt(reviewer, "--env") == "MML_ROLE=reviewer"
    assert tab_shape(st) == ("right", 0.3333, LEFT, GRID3)  # orchestrator/automater | coder/reviewer | coder2
    assert not resizes(st)
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder2"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p12"
    assert start[start.index("--") + 1:] == ["--model", "claude-sonnet-5-5", "--effort", "high", "-n", "MML Coder 2",
                                            "--remote-control", "MML Coder 2"]
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder2"]]
    assert "'Coder brief' and 'Coder 2 brief'" in brief[3] and str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    assert any(a["name"] == "mml-coder2" and a["pane_id"] == "w9:p12" for a in st["agents"])
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == "w9:p13" for a in st["agents"])
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder2", "mml-reviewer"]  # creation order
    assert "mml-coder2 will work in" in proc.stderr and "coder2=w9:p12" in proc.stderr and "reviewer=w9:p13" in proc.stderr


def test_coder2_without_an_automater(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok")
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == lane_layout("w9:p1", coder2=True)[0] == ("right", 0.3333, "w9:p1", GRID3)
    assert not resizes(st)


# (split index -> the ratio herdr "stores", resize pane, direction, amount) for three workers; the stub's split
# indexes are 0 = the coder (right of the orchestrator), 1 = coder2 (right of the coder), 2 = the reviewer (under the coder)
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.5}, "w9:p1", "left", 1 / 6),    # the orchestrator's column came out as a half, not a third
    ({1: 0.8}, "w9:p11", "left", 0.3),     # the coder's column too wide against coder2's
    ({2: 0.7}, "w9:p11", "up", 0.2),       # the coder too tall against the reviewer
])
def test_a_three_worker_grid_is_equalised(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount, abs=1e-3)
    assert tab_shape(st)[1] == pytest.approx(1 / 3, abs=0.01)
    grid = st["tabs"]["w9:t1"]["b"]
    assert [grid["r"], grid["a"]["r"]] == pytest.approx([0.5, 0.5], abs=0.01)


@pytest.mark.parametrize("kind,warning", [
    ("missing", "does not exist"),
    ("not_worktree", "is not a worktree of this repository"),
    ("wrong_branch", "is on branch 'other', not decomp"),
])
def test_coder2_worktree_problems_build_the_team_without_it(tmp_path, kind, warning):
    proc, st = run_team(tmp_path, automater="same", coder2=kind)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: " in proc.stderr and warning in proc.stderr and "without mml-coder2" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder2" in c]


def test_coder2_directory_that_is_not_a_git_repo_is_refused(tmp_path):
    (tmp_path / "MML1-decomp").mkdir()  # exists, but nothing says it is ours
    proc, st = run_team(tmp_path)  # the project dir is not a repository either
    assert proc.returncode == 0, proc.stderr
    assert "is not a worktree of this repository" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)


def test_coder2_can_be_switched_off_and_its_pane_is_then_left_alone(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", env_extra={"MML_CODER2": "0"},
                        extra_agents=[("mml-coder2", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "mml-coder2 disabled (MML_CODER2=0)" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert "w9:p70" not in closes(st)
    assert any(a["name"] == "mml-coder2" and a["pane_id"] == "w9:p70" for a in st["agents"])


def test_a_disabled_coder2_keeps_its_recorded_pane_and_record(tmp_path):
    # the previous run created coder2 and recorded it; MML_CODER2=0 must neither close it nor forget it
    proc, st = run_team(tmp_path, coder2="ok", env_extra={"MML_CODER2": "0"},
                        extra_agents=[("mml-coder2", "w9:p70")],
                        orphans=[("mml-coder2", "w9:p70", "term_70"), ("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p70" not in closes(st) and "w9:p999" in closes(st)  # a real orphan is still closed
    assert any(a["name"] == "mml-coder2" and a["pane_id"] == "w9:p70" for a in st["agents"])
    records = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-coder2 w9:p70 term_70\n" in records and "mml-coder w9:p999" not in records


@pytest.mark.parametrize("kind", ["missing", "not_worktree", "wrong_branch"])
def test_a_coder2_worktree_problem_keeps_its_recorded_pane_and_record(tmp_path, kind):
    proc, st = run_team(tmp_path, coder2=kind, extra_agents=[("mml-coder2", "w9:p70")],
                        orphans=[("mml-coder2", "w9:p70", "term_70")])
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder2" in proc.stderr
    assert "w9:p70" not in closes(st)
    assert any(a["name"] == "mml-coder2" and a["pane_id"] == "w9:p70" for a in st["agents"])
    assert "mml-coder2 w9:p70 term_70\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_a_disabled_coder2_record_of_a_vanished_pane_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", env_extra={"MML_CODER2": "0"},
                        orphans=[("mml-coder2", "w9:p77", "term_77")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p77" not in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_coder2_worktree_directory_can_be_chosen(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", env_extra={"MML_CODER2_DIR": str(tmp_path / "nowhere")})
    assert proc.returncode == 0, proc.stderr
    assert "nowhere does not exist" in proc.stderr and tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)


def test_an_existing_coder2_is_closed_by_name_when_it_is_part_of_the_run(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", extra_agents=[("mml-coder2", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p70" in closes(st) and "w9:p1" not in closes(st)
    assert any(a["name"] == "mml-coder2" and a["pane_id"] == "w9:p12" for a in st["agents"])


def test_coder2_start_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", start_fail_names=["mml-coder2"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder2 (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder2"]]  # nobody to brief
    assert {a["name"] for a in st["agents"]} >= {"mml-coder", "mml-reviewer", "mml-automater"}
    assert "mml-coder2 w9:p12" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the next run closes the pane
    assert "w9:p12" not in closes(st)


def test_coder2_brief_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", brief_fail_names=["mml-coder2"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder2 (non-fatal)" in proc.stderr
    assert "mml-reviewer briefed" in proc.stderr and not closes(st)


def test_a_failure_closes_coder2_with_the_others_and_never_the_automater(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13"}
    assert tab_shape(st) == LEFT


def test_orphaned_coder2_pane_from_a_previous_run_is_closed(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", orphans=[("mml-coder2", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing orphaned mml-coder2 pane w9:p999" in proc.stderr and "w9:p999" in closes(st)


# ---- coder3 (the PC-port lane, worktree $HOME/MML1-lane3 on lane3), mirroring coder2

def test_coder3_gets_a_column_of_its_own_and_its_worktree(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder3="ok")
    assert proc.returncode == 0, proc.stderr
    coder, coder3, reviewer = splits_of(st)
    assert opt(coder, "--cwd") == str(tmp_path / "main") and opt(coder, "--env") == "MML_ROLE=coder"
    assert (opt(coder3, "--pane"), opt(coder3, "--direction"), opt(coder3, "--ratio")) == ("w9:p11", "right", "0.5")
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction"), opt(reviewer, "--ratio")) == ("w9:p11", "down", "0.5")
    assert opt(coder3, "--cwd") == str(tmp_path / "MML1-lane3") and opt(coder3, "--env") == "MML_ROLE=coder"
    assert tab_shape(st) == ("right", 0.3333, LEFT, GRID3)
    assert not resizes(st)
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder3"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p12"
    assert start[start.index("--") + 1:] == ["--model", "claude-sonnet-5-5", "--effort", "high", "-n", "MML Coder 3",
                                            "--remote-control", "MML Coder 3"]
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]]
    assert "'Coder brief' and 'Coder 3 brief'" in brief[3] and str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    assert any(a["name"] == "mml-coder3" and a["pane_id"] == "w9:p12" for a in st["agents"])
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder3", "mml-reviewer"]
    assert "mml-coder3 will work in" in proc.stderr and "coder3=w9:p12" in proc.stderr and "coder2=<none>" in proc.stderr


def test_coder2_and_coder3_get_columns_of_their_own_after_the_coders(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok")
    assert proc.returncode == 0, proc.stderr
    # the column tops first (coder, coder2, coder3), then the reviewer under the coder
    coder, coder2, coder3, reviewer = splits_of(st)
    assert (opt(coder, "--pane"), opt(coder, "--direction"), opt(coder, "--ratio")) == ("w9:p1", "right", "0.25")
    assert (opt(coder2, "--pane"), opt(coder2, "--direction"), opt(coder2, "--ratio")) == ("w9:p11", "right", "0.3333")
    assert (opt(coder3, "--pane"), opt(coder3, "--direction"), opt(coder3, "--ratio")) == ("w9:p12", "right", "0.5")
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction"), opt(reviewer, "--ratio")) == ("w9:p11", "down", "0.5")
    assert opt(coder2, "--cwd") == str(tmp_path / "MML1-decomp") and opt(coder3, "--cwd") == str(tmp_path / "MML1-lane3")
    assert opt(coder, "--cwd") == str(tmp_path / "main") and opt(reviewer, "--cwd") == str(tmp_path / "main")
    # orchestrator/automater | coder/reviewer | coder2 | coder3
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True)[0] == (
        "right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, "w9:p11", "w9:p14"), ("right", 0.5, "w9:p12", "w9:p13")))
    assert not resizes(st)
    for name, pane in (("mml-coder", "w9:p11"), ("mml-coder2", "w9:p12"), ("mml-coder3", "w9:p13"), ("mml-reviewer", "w9:p14")):
        assert any(a["name"] == name and a["pane_id"] == pane for a in st["agents"]), name
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder2", "mml-coder3", "mml-reviewer"]
    # each extra coder is briefed with its own section
    (b2,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder2"]]
    (b3,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]]
    assert "'Coder 2 brief'" in b2[3] and "'Coder 3 brief'" in b3[3] and "'Coder 2 brief'" not in b3[3]


# the grid of every combination of the two extra coders: (coder2, coder3) -> reviewer2 and reviewer3 are off here, so a
# coder without its reviewer stands alone in its column
LAYOUTS = [(None, None), ("ok", None), (None, "ok"), ("ok", "ok")]


def rects(node, rect):
    """Pane id -> (x, y, width, height) of a tab's tree in the stub's 187x60 area, rounded like the stub does."""
    x, y, w, h = rect
    if isinstance(node, str):
        return {node: rect}
    if node["d"] == "right":
        w1 = int(w * node["r"] + 0.5)
        first, second = (x, y, w1, h), (x + w1, y, w - w1, h)
    else:
        h1 = int(h * node["r"] + 0.5)
        first, second = (x, y, w, h1), (x, y + h1, w, h - h1)
    return {**rects(node["a"], first), **rects(node["b"], second)}


def check_geometry(st, left_pane_count, lanes):
    """Every column the same width (the orchestrator's too), every pane of a column the same height (to a cell of
    rounding); `lanes` is the list of worker column sizes (1 or 2 panes), left to right."""
    panes = rects(st["tabs"]["w9:t1"], (0, 0, 187, 60))
    columns = {}
    for x, y, w, h in panes.values():
        columns.setdefault(x, []).append((y, w, h))
    assert len(columns) == len(lanes) + 1
    assert [len(col) for _, col in sorted(columns.items())] == [left_pane_count] + list(lanes)
    widths = [col[0][1] for col in columns.values()]
    assert max(widths) - min(widths) <= 1
    for col in columns.values():
        assert max(h for _, _, h in col) - min(h for _, _, h in col) <= 1
        if len(col) == 1:
            assert col[0][2] == 60  # a pane alone in its column has the full height
    return panes


@pytest.mark.parametrize("with_automater", [True, False])
@pytest.mark.parametrize("coder2,coder3", LAYOUTS)
def test_the_grid_has_equal_panes_for_every_combination(tmp_path, coder2, coder3, with_automater):
    proc, st = run_team(tmp_path, automater="same" if with_automater else None, coder2=coder2, coder3=coder3)
    assert proc.returncode == 0, proc.stderr
    left = LEFT if with_automater else "w9:p1"
    tree, _ = lane_layout(left, coder2=coder2 is not None, coder3=coder3 is not None)
    assert tab_shape(st) == tree
    assert not resizes(st) and "WARN: layout" not in proc.stderr
    n = 2 + (coder2 is not None) + (coder3 is not None)
    assert len(splits_of(st)) == n
    check_geometry(st, 2 if with_automater else 1, [2] + [1] * (n - 2))


# stored ratio of each split of the grid with coder2 and coder3 (reviewers 2 and 3 off) that herdr might get wrong -> the pane
# resized, the direction, the amount. The stub's split indexes are 0 = the coder (right of the orchestrator), 1 = coder2
# (right of the coder), 2 = coder3 (right of coder2), 3 = the reviewer (under the coder), "move" = the automater put back
# below the orchestrator.
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.5}, "w9:p1", "left", 0.25),      # the orchestrator's column came out as a half, not a quarter
    ({0: 0.2}, "w9:p1", "right", 0.05),     # ... too narrow
    ({1: 0.8}, "w9:p11", "left", 0.4667),   # coder's column too wide against the other two
    ({1: 0.25}, "w9:p11", "right", 0.0833), # ... too narrow
    ({2: 0.2}, "w9:p12", "right", 0.3),     # coder2's column too narrow against coder3's
    ({3: 0.2}, "w9:p11", "down", 0.3),      # coder too short against the reviewer
    ({"move": 0.3}, "w9:p1", "down", 0.2),  # orchestrator too short against the automater
])
def test_a_three_lane_grid_is_equalised(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount, abs=1e-3)
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True)[0]  # only the targeted split moved, back to its place
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_every_off_split_of_the_three_lane_grid_is_corrected(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok",
                        ratio_override={0: 0.5, 1: 0.8, 2: 0.2, 3: 0.2, "move": 0.3})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 5
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True)[0]
    assert "WARN: layout" not in proc.stderr


def test_coder3_only_grid_is_equalised(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", ratio_override={2: 0.25})
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == "w9:p11" and opt(resize, "--direction") == "down"
    assert float(opt(resize, "--amount")) == pytest.approx(0.25, abs=1e-3)
    assert tab_shape(st) == ("right", 0.3333, "w9:p1", GRID3)


def test_a_split_holding_a_pane_that_is_not_ours_is_left_alone(tmp_path):
    # the automater beside us (not parkable): the split that holds it is the user's; ours are still judged
    proc, st = run_team(tmp_path, automater="same", automater_below=False, coder2="ok", ratio_override={2: 0.7})
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)  # the coder/coder2 split only
    assert opt(resize, "--pane") == "w9:p11" and opt(resize, "--direction") == "up"
    root = st["tabs"]["w9:t1"]
    assert shape(root["b"]) == "w9:p50" and root["r"] == 0.5  # the user's split is as it was
    (tmp_path / "again").mkdir()
    proc, st = run_team(tmp_path / "again", automater="same", third_pane=True, coder2="ok")
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st) and st["tabs"]["w9:t1"]["r"] == 0.5


@pytest.mark.parametrize("kind,warning", [
    ("missing", "does not exist"),
    ("not_worktree", "is not a worktree of this repository"),
    ("wrong_branch", "is on branch 'other', not lane3"),
])
def test_coder3_worktree_problems_build_the_team_without_it(tmp_path, kind, warning):
    proc, st = run_team(tmp_path, automater="same", coder3=kind)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: " in proc.stderr and warning in proc.stderr and "without mml-coder3" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder3" in c]


def test_a_coder3_problem_leaves_coder2_in_the_team(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="wrong_branch")
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder3" in proc.stderr and "without mml-coder2" not in proc.stderr
    assert tab_shape(st) == ("right", 0.3333, LEFT, GRID3)
    assert any(a["name"] == "mml-coder2" for a in st["agents"]) and not any(a["name"] == "mml-coder3" for a in st["agents"])


def test_coder3_worktree_directory_can_be_chosen(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", env_extra={"MML_CODER3_DIR": str(tmp_path / "nowhere")})
    assert proc.returncode == 0, proc.stderr
    assert "nowhere does not exist" in proc.stderr and tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)


def test_coder3_worktree_that_is_our_own_directory_is_refused(tmp_path):
    main = make_worktree(tmp_path, "missing", "coder3")[0]
    # our own checkout on lane3, so the branch check passes and only the own-directory guard can refuse
    subprocess.run(["git", "-C", str(main), "checkout", "-q", "-b", "lane3"], check=True, capture_output=True)
    proc, st = run_team(tmp_path, env_extra={"MML_CODER3_DIR": str(main), "CLAUDE_PROJECT_DIR": str(main)})
    assert proc.returncode == 0, proc.stderr
    assert "WARN: the coder3 worktree is our own working directory; building the team without mml-coder3" in proc.stderr
    assert "is on branch" not in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder3" in c]


def test_coder3_directory_inside_a_valid_worktree_is_refused(tmp_path):
    main, wt = make_worktree(tmp_path, "ok", "coder3")
    sub = wt / "sub"
    sub.mkdir()  # same git common dir, on lane3, but not the top of the worktree
    proc, st = run_team(tmp_path, env_extra={"MML_CODER3_DIR": str(sub), "CLAUDE_PROJECT_DIR": str(main)})
    assert proc.returncode == 0, proc.stderr
    assert f"WARN: {sub} is not the top of a worktree; building the team without mml-coder3" in proc.stderr
    assert "is on branch" not in proc.stderr and "our own working directory" not in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder3" in c]


def test_coder3_can_be_switched_off_and_its_pane_is_then_left_alone(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", env_extra={"MML_CODER3": "0"},
                        extra_agents=[("mml-coder3", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "mml-coder3 disabled (MML_CODER3=0)" in proc.stderr
    assert tab_shape(st) == ("right", 0.3333, "w9:p1", GRID3)  # coder2 is still there
    assert "w9:p70" not in closes(st)
    assert any(a["name"] == "mml-coder3" and a["pane_id"] == "w9:p70" for a in st["agents"])
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder3"]]


def test_a_disabled_coder3_keeps_its_recorded_pane_and_record(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", env_extra={"MML_CODER3": "0"},
                        extra_agents=[("mml-coder3", "w9:p70")],
                        orphans=[("mml-coder3", "w9:p70", "term_70"), ("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p70" not in closes(st) and "w9:p999" in closes(st)  # a real orphan is still closed
    assert "leaving recorded mml-coder3 pane w9:p70 alone (mml-coder3 is not part of this run)" in proc.stderr
    records = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-coder3 w9:p70 term_70\n" in records and "mml-coder w9:p999" not in records


@pytest.mark.parametrize("kind", ["missing", "not_worktree", "wrong_branch"])
def test_a_coder3_worktree_problem_keeps_its_recorded_pane_and_record(tmp_path, kind):
    proc, st = run_team(tmp_path, coder3=kind, extra_agents=[("mml-coder3", "w9:p70")],
                        orphans=[("mml-coder3", "w9:p70", "term_70")])
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder3" in proc.stderr
    assert "w9:p70" not in closes(st)
    assert any(a["name"] == "mml-coder3" and a["pane_id"] == "w9:p70" for a in st["agents"])
    assert "mml-coder3 w9:p70 term_70\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_a_disabled_coder3_record_of_a_vanished_pane_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", env_extra={"MML_CODER3": "0"},
                        orphans=[("mml-coder3", "w9:p77", "term_77")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p77" not in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_an_existing_coder3_is_closed_by_name_when_it_is_part_of_the_run(tmp_path):
    # the hand-made pane of 2026-10-06 has no record: the name finds it
    proc, st = run_team(tmp_path, coder3="ok", extra_agents=[("mml-coder3", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "closing existing mml-coder3 pane w9:p70" in proc.stderr
    assert "w9:p70" in closes(st) and "w9:p1" not in closes(st)
    assert any(a["name"] == "mml-coder3" and a["pane_id"] == "w9:p12" for a in st["agents"])


def test_coder3_start_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", start_fail_names=["mml-coder3"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder3 (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]]  # nobody to brief
    assert {a["name"] for a in st["agents"]} >= {"mml-coder", "mml-coder2", "mml-reviewer", "mml-automater"}
    assert "mml-coder3 w9:p13" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the next run closes the pane
    assert "w9:p13" not in closes(st)


def test_coder3_brief_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", brief_fail_names=["mml-coder3"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder3 (non-fatal)" in proc.stderr
    assert "mml-reviewer briefed" in proc.stderr and not closes(st)


def test_a_failure_closes_coder3_with_the_others_and_never_the_automater(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok",
                        start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13", "w9:p14"}
    assert tab_shape(st) == LEFT


@pytest.mark.parametrize("index,who,created", [
    (1, "coder2", {"w9:p11"}),                  # the second column's top fails after the coder's
    (2, "coder3", {"w9:p11", "w9:p12"}),        # the third column's top fails after the two before it
    (3, "reviewer", {"w9:p11", "w9:p12", "w9:p13"}),  # the reviewer (under the coder) fails after all three tops
])
def test_a_failed_worker_split_closes_what_the_run_created(tmp_path, index, who, created):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", split_fails=[index])
    assert proc.returncode != 0
    assert f"FAILED: herdr pane split ({who})" in proc.stderr and "mml-automater is back in tab w9:t1" in proc.stderr
    assert set(closes(st)) == created and "w9:p50" not in closes(st)
    assert tab_shape(st) == LEFT


def test_orphaned_coder3_pane_from_a_previous_run_is_closed(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", orphans=[("mml-coder3", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing orphaned mml-coder3 pane w9:p999" in proc.stderr and "w9:p999" in closes(st)


def test_a_prefixed_run_with_coder3_leaves_the_live_coder3_alone(tmp_path):
    live = "mml-coder3 w9:p73 term_73\n"
    proc, st = run_team(tmp_path, env_extra={"MML_TEAM_PREFIX": "zz"}, coder3="ok",
                        extra_agents=[("mml-coder3", "w9:p73")], cache_files={"mml-team.panes": live})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p73" not in closes(st)
    cache = tmp_path / "cache"
    assert (cache / "mml-team.panes").read_text() == live
    assert "zz-coder3 " in (cache / "zz-team.panes").read_text()
    assert any(a["name"] == "zz-coder3" for a in st["agents"]) and any(a["name"] == "mml-coder3" for a in st["agents"])


def test_a_test_prefix_keeps_the_live_names_out_of_reach(tmp_path):
    proc, st = run_team(tmp_path, automater=None, env_extra={"MML_TEAM_PREFIX": "zz"},
                        extra_agents=[("mml-coder", "w9:p70"), ("mml-reviewer", "w9:p71")])
    assert proc.returncode == 0, proc.stderr
    assert not {"w9:p70", "w9:p71"} & set(closes(st))
    names = {a["name"] for a in st["agents"]}
    assert {"zz-coder", "zz-reviewer", "mml-coder", "mml-reviewer"} <= names


def test_a_prefixed_run_leaves_the_live_teams_panes_and_records_alone(tmp_path):
    live = "mml-coder w9:p70 term_70\nmml-reviewer w9:p71 term_71\nmml-coder2 w9:p72 term_72\n"
    proc, st = run_team(tmp_path, env_extra={"MML_TEAM_PREFIX": "zz"}, coder2="ok",
                        extra_agents=[("mml-coder", "w9:p70"), ("mml-reviewer", "w9:p71"), ("mml-coder2", "w9:p72")],
                        cache_files={"mml-team.panes": live})
    assert proc.returncode == 0, proc.stderr
    assert not {"w9:p70", "w9:p71", "w9:p72"} & set(closes(st))
    cache = tmp_path / "cache"
    assert (cache / "mml-team.panes").read_text() == live  # the live team's records, byte for byte
    mine = (cache / "zz-team.panes").read_text()
    assert "zz-coder " in mine and "zz-reviewer " in mine and "mml-" not in mine
    assert (cache / "zz-team.lock").exists() and not (cache / "mml-team.lock").exists()


def test_the_default_prefix_keeps_the_live_state_file_name(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" in closes(st)  # read from mml-team.panes as before
    assert "mml-reviewer w9:p12" in (tmp_path / "cache" / "mml-team.panes").read_text()
    assert (tmp_path / "cache" / "mml-team.lock").exists()


def test_a_prefixed_orphan_pass_never_closes_the_real_automater(tmp_path):
    proc, st = run_team(tmp_path, automater="same", env_extra={"MML_TEAM_PREFIX": "zz"},
                        cache_files={"zz-team.panes": "zz-reviewer w9:p50 term_50\n"})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p50" not in closes(st) and "never closing it" in proc.stderr


def test_orphan_state_listing_the_automater_does_not_close_it(tmp_path):
    proc, st = run_team(
        tmp_path, automater="same",
        orphans=[("mml-reviewer", "w9:p50", "term_50"), ("mml-coder", "w9:p999", "term_999")],
    )
    assert proc.returncode == 0, proc.stderr
    assert "w9:p50" not in closes(st)
    assert "w9:p999" in closes(st)  # a genuine orphan is still cleaned up
    assert "never closing it" in proc.stderr
    assert any(a["name"] == "mml-automater" for a in st["agents"])


def test_cleanup_trap_never_closes_the_automater(tmp_path):
    # A failure after the panes exist runs the EXIT trap. Make the reviewer split "return" the
    # automater's own pane (as a Herdr pane-id reuse could), then fail the reviewer start: the trap
    # holds an entry for that pane and must still leave it open.
    proc, st = run_team(
        tmp_path, automater="same", split_returns=[None, "w9:p50"],
        start_failures=[{"code": "agent_start_failed"}],
    )
    assert proc.returncode != 0
    assert "cleanup: run failed" in proc.stderr and "never closing it" in proc.stderr
    assert "w9:p50" not in closes(st)
    assert any(a["name"] == "mml-automater" for a in st["agents"])


# `agent get` answers that do not positively establish the pane is not the automater: both cleanup
# paths must leave the pane alone (fail closed). null_name (an explicitly unnamed agent) is fine.
UNPROVEN = ["no_result", "empty_result", "no_agent_name", "agent_not_object", "agent_null", "name_number",
            "invalid_json", "fail_other"]


@pytest.mark.parametrize("mode", UNPROVEN)
def test_orphan_pass_fails_closed_on_unproven_identity(tmp_path, mode):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")],
                        agent_get_modes={"w9:p999": mode})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st)
    assert "never closing it" in proc.stderr


@pytest.mark.parametrize("mode", UNPROVEN)
def test_cleanup_trap_fails_closed_on_unproven_identity(tmp_path, mode):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        agent_get_modes={"w9:p999": mode})
    assert proc.returncode != 0
    assert "cleanup: run failed" in proc.stderr and "never closing it" in proc.stderr
    assert "w9:p999" not in closes(st)


@pytest.mark.parametrize("mode", ["null_name", None])  # unnamed agent / agent_not_found
def test_cleanup_paths_still_close_a_proven_non_automater(tmp_path, mode):
    modes = {"w9:p999": mode} if mode else {}
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], agent_get_modes=modes)
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" in closes(st)
    trap_dir = tmp_path / "trap"
    trap_dir.mkdir()
    proc, st = run_team(trap_dir, split_returns=[None, "w9:p999"],
                        start_failures=[{"code": "agent_start_failed"}], agent_get_modes=modes)
    assert proc.returncode != 0
    assert "w9:p999" in closes(st)


@pytest.mark.parametrize("role_name", ["mml-coder", "mml-coder2", "mml-coder3", "mml-coder4", "mml-reviewer", "mml-reviewer2",
                                       "mml-reviewer3", "mml-coder5", "mml-reviewer4", "mml-automater"])
def test_should_run_refuses_from_worker_panes(tmp_path, role_name):
    proc, st = run_team(tmp_path, own_name=role_name)
    assert proc.returncode == 0
    assert not splits_of(st)
    assert not closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"]]


# ---- coder4 (matching lane 4, worktree $HOME/MML1-lane4 on lane4) and reviewer2 (a second Codex reviewer)

# The panes of the larger grids. The tops of the columns are created first (p11 coder, p12 coder2 or the next lane, ...),
# then the seconds (the reviewers under their coders); see lane_layout.


def test_coder4_gets_a_column_of_its_own_after_the_lanes_and_its_worktree(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder4="ok")
    assert proc.returncode == 0, proc.stderr
    coder, coder4, reviewer = splits_of(st)
    assert opt(coder, "--cwd") == str(tmp_path / "main") and opt(coder, "--env") == "MML_ROLE=coder"
    assert (opt(coder4, "--pane"), opt(coder4, "--direction"), opt(coder4, "--ratio")) == ("w9:p11", "right", "0.5")
    assert opt(coder4, "--cwd") == str(tmp_path / "MML1-lane4") and opt(coder4, "--env") == "MML_ROLE=coder"
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction")) == ("w9:p11", "down")
    assert tab_shape(st) == ("right", 0.3333, LEFT, GRID3)
    assert not resizes(st)
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder4"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p12"
    assert start[start.index("--") + 1:] == ["--model", "claude-sonnet-5-5", "--effort", "high", "-n", "MML Coder 4",
                                            "--remote-control", "MML Coder 4"]
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder4"]]
    assert "'Coder brief' and 'Coder 4 brief'" in brief[3] and str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder4", "mml-reviewer"]
    assert "mml-coder4 will work in" in proc.stderr and "coder4=w9:p12" in proc.stderr and "reviewer2=<none>" in proc.stderr


def test_the_full_team_with_coder4_is_a_grid_of_four_lane_columns(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="ok", reviewer2=True, reviewer3=True)
    assert proc.returncode == 0, proc.stderr
    # the column tops first (coder, coder2, coder3, coder4), then each pair's second pane (reviewer, reviewer2, reviewer3)
    splits = splits_of(st)
    assert [(opt(c, "--pane"), opt(c, "--direction"), opt(c, "--ratio")) for c in splits] == [
        ("w9:p1", "right", "0.2"), ("w9:p11", "right", "0.25"), ("w9:p12", "right", "0.3333"), ("w9:p13", "right", "0.5"),
        ("w9:p11", "down", "0.5"), ("w9:p12", "down", "0.5"), ("w9:p13", "down", "0.5")]
    main = str(tmp_path / "main")
    assert [opt(c, "--cwd") for c in splits] == [main, str(tmp_path / "MML1-decomp"), str(tmp_path / "MML1-lane3"),
                                                 str(tmp_path / "MML1-lane4"), main, main, main]
    tree, panes = lane_layout(LEFT, coder2=True, coder3=True, coder4=True, reviewer2=True, reviewer3=True)
    assert tab_shape(st) == tree
    assert not resizes(st) and "WARN" not in proc.stderr
    for role, pane in panes.items():
        assert any(a["name"] == "mml-" + role and a["pane_id"] == pane for a in st["agents"]), role
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder2", "mml-coder3", "mml-coder4", "mml-reviewer", "mml-reviewer2", "mml-reviewer3"]
    briefs = {c[2]: c[3] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]}
    assert "'Coder 4 brief'" in briefs["mml-coder4"] and "'Coder 3 brief'" not in briefs["mml-coder4"]
    for name in ("mml-reviewer2", "mml-reviewer3"):
        assert "'Reviewer brief'" in briefs[name] and briefs[name] == briefs["mml-reviewer"]
    check_geometry(st, 2, [2, 2, 2, 1])


@pytest.mark.parametrize("reviewer2,reviewer3", [(False, False), (True, False), (False, True), (True, True)])
def test_coder2_coder3_coder4_trees(tmp_path, reviewer2, reviewer3):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=reviewer2, reviewer3=reviewer3)
    assert proc.returncode == 0, proc.stderr
    tree, _ = lane_layout("w9:p1", coder2=True, coder3=True, coder4=True, reviewer2=reviewer2, reviewer3=reviewer3)
    assert tab_shape(st) == tree  # no automater: a full-height orchestrator
    assert not resizes(st)


COMBOS = [(c2, c3, c4, r2, r3) for c2 in (False, True) for c3 in (False, True) for c4 in (False, True)
          for r2 in (False, True) for r3 in (False, True)]


@pytest.mark.parametrize("coder2,coder3,coder4,reviewer2,reviewer3", COMBOS)
def test_the_lane_grid_has_equal_panes_in_order_for_every_combination(tmp_path, coder2, coder3, coder4, reviewer2, reviewer3):
    proc, st = run_team(tmp_path, automater="same", coder2="ok" if coder2 else None, coder3="ok" if coder3 else None,
                        coder4="ok" if coder4 else None, reviewer2=reviewer2, reviewer3=reviewer3)
    assert proc.returncode == 0, proc.stderr
    present = dict(coder2=coder2, coder3=coder3, coder4=coder4, reviewer2=reviewer2, reviewer3=reviewer3)
    tree, panes = lane_layout(LEFT, **present)
    n = len(panes)
    assert len(splits_of(st)) == n and not resizes(st) and "WARN: layout" not in proc.stderr  # (a missing worktree is a WARN)
    assert tab_shape(st) == tree
    by_pane = {a["pane_id"]: a["name"] for a in st["agents"]}
    assert {a["name"][len("mml-"):]: a["pane_id"] for a in st["agents"]
            if a["name"] not in ("mml-orchestrator", "mml-automater")} == panes
    # read column by column, top to bottom: the lanes come in the order coder|reviewer, coder2|reviewer2, coder3|reviewer3, coder4
    rects_ = rects(st["tabs"]["w9:t1"], (0, 0, 187, 60))
    ordered = [by_pane[p][len("mml-"):] for p in sorted((p for p in rects_ if p not in ("w9:p1", "w9:p50")),
                                                       key=lambda p: (rects_[p][0], rects_[p][1]))]
    expected = [m for lane in (("coder", "reviewer"), ("coder2", "reviewer2"), ("coder3", "reviewer3"), ("coder4",)) for m in lane if m in panes]
    assert ordered == expected
    lanes = [len([m for m in lane if m in panes]) for lane in (("coder", "reviewer"), ("coder2", "reviewer2"),
                                                              ("coder3", "reviewer3"), ("coder4",))]
    check_geometry(st, 2, [k for k in lanes if k])


# the stub's split indexes for the default team (coder2, coder3, reviewer2 and reviewer3 on): 0 coder (right of the
# orchestrator), 1 coder2, 2 coder3, 3 reviewer, 4 reviewer2, 5 reviewer3 (under the tops p11, p12, p13); "move" is the
# automater put back below the orchestrator
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.5}, "w9:p1", "left", 0.25),          # the orchestrator's column came out as a half, not a quarter
    ({0: 0.1}, "w9:p1", "right", 0.15),
    ({1: 0.8}, "w9:p11", "left", 0.4667),       # the coder's column too wide: 1 of 3 columns
    ({2: 0.2}, "w9:p12", "right", 0.3),         # coder2's column too narrow: 1 of 2
    ({3: 0.7}, "w9:p11", "up", 0.2),            # coder too tall against the reviewer
    ({4: 0.3}, "w9:p12", "down", 0.2),          # coder2 too short against reviewer2
    ({5: 0.9}, "w9:p13", "up", 0.4),            # coder3 too tall against reviewer3
    ({"move": 0.3}, "w9:p1", "down", 0.2),      # orchestrator too short against the automater
])
def test_the_default_grid_is_equalised(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount, abs=1e-3)
    assert tab_shape(st) == FULL_TREE
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_every_off_split_of_the_default_grid_is_corrected(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        ratio_override={0: 0.5, 1: 0.8, 2: 0.2, 3: 0.7, 4: 0.3, 5: 0.9, "move": 0.3})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 7
    assert tab_shape(st) == FULL_TREE
    assert "WARN: layout" not in proc.stderr


@pytest.mark.parametrize("kind,warning", [
    ("missing", "does not exist"),
    ("not_worktree", "is not a worktree of this repository"),
    ("wrong_branch", "is on branch 'other', not lane4"),
])
def test_coder4_worktree_problems_build_the_team_without_it(tmp_path, kind, warning):
    proc, st = run_team(tmp_path, automater="same", coder4=kind)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: " in proc.stderr and warning in proc.stderr and "without mml-coder4" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder4" in c]


def test_a_coder4_problem_leaves_the_others_in_the_team(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="wrong_branch", reviewer2=True)
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder4" in proc.stderr and "without mml-coder2" not in proc.stderr
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder2", "mml-coder3", "mml-reviewer2"} <= names and "mml-coder4" not in names
    # three lanes: coder/reviewer, coder2/reviewer2, coder3 alone in the last column, full height
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True, reviewer2=True)[0]


def test_coder4_worktree_directory_can_be_chosen(tmp_path):
    proc, st = run_team(tmp_path, coder4="ok", env_extra={"MML_CODER4_DIR": str(tmp_path / "nowhere")})
    assert proc.returncode == 0, proc.stderr
    assert "nowhere does not exist" in proc.stderr and tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)


def test_coder4_worktree_that_is_our_own_directory_is_refused(tmp_path):
    main = make_worktree(tmp_path, "missing", "coder4")[0]
    subprocess.run(["git", "-C", str(main), "checkout", "-q", "-b", "lane4"], check=True, capture_output=True)
    proc, st = run_team(tmp_path, env_extra={"MML_CODER4_DIR": str(main), "CLAUDE_PROJECT_DIR": str(main)})
    assert proc.returncode == 0, proc.stderr
    assert "WARN: the coder4 worktree is our own working directory; building the team without mml-coder4" in proc.stderr
    assert not [c for c in st["calls"] if "mml-coder4" in c]


def test_coder4_can_be_switched_off_and_its_pane_is_then_left_alone(tmp_path):
    proc, st = run_team(tmp_path, coder4="ok", env_extra={"MML_CODER4": "0"}, extra_agents=[("mml-coder4", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "mml-coder4 disabled (MML_CODER4=0)" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert "w9:p70" not in closes(st)
    assert any(a["name"] == "mml-coder4" and a["pane_id"] == "w9:p70" for a in st["agents"])
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder4"]]


def test_a_disabled_coder4_keeps_its_recorded_pane_and_record(tmp_path):
    proc, st = run_team(tmp_path, coder4="ok", env_extra={"MML_CODER4": "0"}, extra_agents=[("mml-coder4", "w9:p70")],
                        orphans=[("mml-coder4", "w9:p70", "term_70"), ("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p70" not in closes(st) and "w9:p999" in closes(st)  # a real orphan is still closed
    assert "leaving recorded mml-coder4 pane w9:p70 alone (mml-coder4 is not part of this run)" in proc.stderr
    records = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-coder4 w9:p70 term_70\n" in records and "mml-coder w9:p999" not in records


@pytest.mark.parametrize("kind", ["missing", "not_worktree", "wrong_branch"])
def test_a_coder4_worktree_problem_keeps_its_recorded_pane_and_record(tmp_path, kind):
    proc, st = run_team(tmp_path, coder4=kind, extra_agents=[("mml-coder4", "w9:p70")],
                        orphans=[("mml-coder4", "w9:p70", "term_70")])
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder4" in proc.stderr and "w9:p70" not in closes(st)
    assert "mml-coder4 w9:p70 term_70\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_an_existing_coder4_is_closed_by_name_when_it_is_part_of_the_run(tmp_path):
    proc, st = run_team(tmp_path, coder4="ok", extra_agents=[("mml-coder4", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "closing existing mml-coder4 pane w9:p70" in proc.stderr and "w9:p70" in closes(st)
    assert any(a["name"] == "mml-coder4" and a["pane_id"] == "w9:p12" for a in st["agents"])


def test_coder4_start_and_brief_failures_are_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder4="ok", start_fail_names=["mml-coder4"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder4 (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder4"]]
    assert "mml-coder4 w9:p12" in (tmp_path / "cache" / "mml-team.panes").read_text()
    (tmp_path / "b").mkdir()
    proc, st = run_team(tmp_path / "b", coder4="ok", brief_fail_names=["mml-coder4"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder4 (non-fatal)" in proc.stderr and "mml-reviewer briefed" in proc.stderr
    assert not closes(st)


def test_orphaned_coder4_pane_from_a_previous_run_is_closed(tmp_path):
    proc, st = run_team(tmp_path, coder4="ok", orphans=[("mml-coder4", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing orphaned mml-coder4 pane w9:p999" in proc.stderr and "w9:p999" in closes(st)


def test_a_failure_closes_every_worker_and_never_the_automater(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13", "w9:p14", "w9:p15", "w9:p16"}
    assert tab_shape(st) == LEFT


@pytest.mark.parametrize("index,who,created", [
    (1, "coder2", {"w9:p11"}),
    (3, "coder4", {"w9:p11", "w9:p12", "w9:p13"}),
    (4, "reviewer", {"w9:p11", "w9:p12", "w9:p13", "w9:p14"}),
    (5, "reviewer2", {"w9:p11", "w9:p12", "w9:p13", "w9:p14", "w9:p15"}),
])
def test_a_failed_split_of_the_full_grid_closes_what_the_run_created(tmp_path, index, who, created):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        split_fails=[index])
    assert proc.returncode != 0
    assert f"FAILED: herdr pane split ({who})" in proc.stderr and "mml-automater is back in tab w9:t1" in proc.stderr
    assert set(closes(st)) == created and "w9:p50" not in closes(st)
    assert tab_shape(st) == LEFT


def test_a_prefixed_run_with_coder4_and_reviewer2_leaves_the_live_ones_alone(tmp_path):
    live = "mml-coder4 w9:p73 term_73\nmml-reviewer2 w9:p74 term_74\n"
    proc, st = run_team(tmp_path, env_extra={"MML_TEAM_PREFIX": "zz"}, coder4="ok", reviewer2=True,
                        extra_agents=[("mml-coder4", "w9:p73"), ("mml-reviewer2", "w9:p74")],
                        cache_files={"mml-team.panes": live})
    assert proc.returncode == 0, proc.stderr
    assert not {"w9:p73", "w9:p74"} & set(closes(st))
    cache = tmp_path / "cache"
    assert (cache / "mml-team.panes").read_text() == live
    mine = (cache / "zz-team.panes").read_text()
    assert "zz-coder4 " in mine and "zz-reviewer2 " in mine and "mml-" not in mine


# ---- reviewer2

def test_reviewer2_is_started_renamed_and_briefed_like_the_reviewer(tmp_path):
    proc, st = run_team(tmp_path, automater="same", reviewer2=True)
    assert proc.returncode == 0, proc.stderr
    # three workers: coder over the reviewer, reviewer2 alone (full height) in the second column
    coder, reviewer2, reviewer = splits_of(st)
    assert (opt(reviewer2, "--pane"), opt(reviewer2, "--direction"), opt(reviewer2, "--ratio")) == ("w9:p11", "right", "0.5")
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction"), opt(reviewer, "--ratio")) == ("w9:p11", "down", "0.5")
    assert opt(reviewer2, "--cwd") == str(tmp_path) and opt(reviewer2, "--env") == "MML_ROLE=reviewer"
    assert tab_shape(st) == ("right", 0.3333, LEFT, GRID3)
    (start1,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer"]]
    (start2,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer2"]]
    assert opt(start2, "--kind") == "codex" and opt(start2, "--pane") == "w9:p12"
    assert start2[start2.index("--") + 1:] == start1[start1.index("--") + 1:]  # the same Codex flags
    prompts_ = [c for c in st["calls"] if c[:2] == ["agent", "prompt"] and c[2] == "mml-reviewer2"]
    assert [c[3] for c in prompts_][0] == "/rename MML Reviewer 2"
    assert "'Reviewer brief'" in prompts_[1][3] and len(prompts_) == 2
    (rename1,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer"] and "/rename" in c[3]]
    assert rename1[3] == "/rename MML Reviewer"  # the reviewer's title is unchanged
    assert any(a["name"] == "mml-reviewer2" and a["pane_id"] == "w9:p12" for a in st["agents"])
    assert "reviewer2=w9:p12" in proc.stderr and "mml-reviewer2 briefed" in proc.stderr


def test_reviewer2_can_be_switched_off_and_its_pane_is_then_left_alone(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, env_extra={"MML_REVIEWER2": "0"}, extra_agents=[("mml-reviewer2", "w9:p70")])
    assert proc.returncode == 0, proc.stderr
    assert "mml-reviewer2 disabled (MML_REVIEWER2=0)" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert "w9:p70" not in closes(st)
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer2"]]


def test_a_disabled_reviewer2_keeps_its_recorded_pane_and_record(tmp_path):
    proc, st = run_team(tmp_path, env_extra={"MML_REVIEWER2": "0"}, extra_agents=[("mml-reviewer2", "w9:p70")],
                        orphans=[("mml-reviewer2", "w9:p70", "term_70"), ("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p70" not in closes(st) and "w9:p999" in closes(st)
    assert "leaving recorded mml-reviewer2 pane w9:p70 alone (mml-reviewer2 is not part of this run)" in proc.stderr
    assert "mml-reviewer2 w9:p70 term_70\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_an_existing_reviewer2_is_closed_by_name_and_its_orphan_pane_too(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, extra_agents=[("mml-reviewer2", "w9:p70")],
                        orphans=[("mml-reviewer2", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing existing mml-reviewer2 pane w9:p70" in proc.stderr
    assert "closing orphaned mml-reviewer2 pane w9:p999" in proc.stderr
    assert {"w9:p70", "w9:p999"} <= set(closes(st))
    assert any(a["name"] == "mml-reviewer2" and a["pane_id"] == "w9:p12" for a in st["agents"])


def test_reviewer2_gets_the_same_self_update_retry(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, start_failures2=[{"code": "agent_not_running"}])
    assert proc.returncode == 0, proc.stderr
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer2"]]) == 2
    assert "mml-reviewer2 process exited before it could start" in proc.stderr and "mml-reviewer2 briefed" in proc.stderr


def test_reviewer2_stale_name_is_cleared_on_its_own_pane(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, start_failures2=[{"code": "agent_name_taken", "holder": "own", "stale": True}])
    assert proc.returncode == 0, proc.stderr
    assert clears(st) == [["agent", "rename", "w9:p12", "--clear"]]
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer2"]]) == 2


@pytest.mark.parametrize("scenario", [
    {"start_fail_names": ["mml-reviewer2"]},                                 # the start fails outright
    {"start_failures2": [{"code": "agent_not_running"}] * 3},                # a self-update on every attempt
    {"brief_fail_names": ["mml-reviewer2"]},                                 # /rename (and the brief) time out
], ids=["start", "self-update-bound", "rename"])
def test_reviewer2_failure_is_not_fatal(tmp_path, scenario):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="ok", reviewer2=True, **scenario)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer2: " in proc.stderr and "(non-fatal)" in proc.stderr
    assert "WARN: mml-reviewer2 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not closes(st)  # the EXIT trap closed nothing: the run is a success
    # everything else is up, and the next run finds reviewer2's pane through the state file
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder", "mml-coder2", "mml-coder3", "mml-coder4", "mml-reviewer", "mml-automater"} <= names
    assert "mml-reviewer briefed" in proc.stderr and "team setup complete" in proc.stderr
    assert "mml-reviewer2 w9:p16" in (tmp_path / "cache" / "mml-team.panes").read_text()
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True, coder4=True, reviewer2=True)[0]


def _calls_of(st, name):
    return [(i, c) for i, c in enumerate(st["calls"]) if c[2:3] == [name] and c[:2] in (["agent", "prompt"], ["agent", "get"])]


def test_reviewer2_is_accepted_only_once_its_title_is_observed(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True)
    assert proc.returncode == 0, proc.stderr
    calls = _calls_of(st, "mml-reviewer2")
    kinds = [("rename" if c[0] == "agent" and c[1] == "prompt" and "/rename" in c[3] else
              "brief" if c[1] == "prompt" else "get") for _, c in calls]
    assert kinds == ["rename", "get", "brief"]  # read back before the brief
    assert 'mml-reviewer2 title is "MML Reviewer 2"' in proc.stderr


def test_reviewer2_rename_is_sent_again_while_the_title_is_unchanged(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, rename_ignore={"mml-reviewer2": 2})
    assert proc.returncode == 0, proc.stderr
    renames = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" in c[3]]
    assert len(renames) == 3 and proc.stderr.count('title is not "MML Reviewer 2" after /rename') == 2
    assert "WARN: mml-reviewer2" not in proc.stderr and "mml-reviewer2 briefed" in proc.stderr
    assert next(a for a in st["agents"] if a["name"] == "mml-reviewer2")["terminal_title_stripped"] == "MML Reviewer 2 | MML1"
    # nothing was briefed before the title was seen
    last_rename = max(i for i, c in enumerate(st["calls"])
                      if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" in c[3])
    first_brief = min(i for i, c in enumerate(st["calls"])
                      if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" not in c[3])
    assert last_rename < first_brief


def test_reviewer2_title_never_changing_is_a_non_fatal_warning(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        rename_ignore={"mml-reviewer2": 99})
    assert proc.returncode == 0, proc.stderr
    renames = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" in c[3]]
    assert len(renames) == 3  # TITLE_RENAMES, then it gives up
    assert 'WARN: mml-reviewer2: mml-reviewer2: session title is still not "MML Reviewer 2"' in proc.stderr
    assert "WARN: mml-reviewer2 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" not in c[3]]  # not briefed
    assert not closes(st) and "mml-reviewer briefed" in proc.stderr and "team setup complete" in proc.stderr
    assert "mml-reviewer2 w9:p16" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_the_reviewers_own_rename_is_not_title_checked(tmp_path):
    proc, st = run_team(tmp_path, rename_ignore={"mml-reviewer": 99})
    assert proc.returncode == 0, proc.stderr
    assert len([c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer"] and "/rename" in c[3]]) == 1
    assert not [c for c in st["calls"] if c[:3] == ["agent", "get", "mml-reviewer"]]


def test_a_reviewer_failure_is_still_fatal_with_reviewer2_on(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0 and "FAILED:" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer2"]]
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13"}


def test_a_failed_reviewer2_leaves_the_reviewer_briefed_and_the_orchestrator_named(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True, start_fail_names=["mml-reviewer2"])
    assert proc.returncode == 0, proc.stderr
    assert "orchestrator name still intact" in proc.stderr or "orchestrator name re-applied" in proc.stderr
    briefs_ = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer"] and "Reviewer brief" in c[3]]
    assert len(briefs_) == 1


# ---- reviewer3, the lane layout and the unnamed automater (.team/m7-teamrv3-r1-task.md)

@pytest.mark.parametrize("own_name,prefix", [("zz-coder5", "zz"), ("zz-reviewer3", "zz"), ("zz-reviewer4", "zz"), ("zz-automater", "zz"),
                                             ("mml-reviewer3", "zz"), ("mml-coder5", "zz")])
def test_should_run_refuses_any_coder_or_reviewer_name_under_any_prefix(tmp_path, own_name, prefix):
    proc, st = run_team(tmp_path, own_name=own_name, env_extra={"MML_TEAM_PREFIX": prefix})
    assert proc.returncode == 0
    assert not splits_of(st) and not closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"]]


def test_an_orchestrator_name_still_runs(tmp_path):
    proc, st = run_team(tmp_path, own_name="mml-orchestrator")
    assert proc.returncode == 0, proc.stderr
    assert len(splits_of(st)) == 2


def test_the_default_team_is_the_lane_grid(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        env_extra={"MML_CODER4": "0"})  # the user's setting: coder4 is retired
    assert proc.returncode == 0, proc.stderr
    # orchestrator | coder    | coder2    | coder3
    # automater    | reviewer | reviewer2 | reviewer3
    p = lambda n: "w9:p%d" % n
    assert tab_shape(st) == ("right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, p(11), p(14)),
                                                    ("right", 0.5, ("down", 0.5, p(12), p(15)), ("down", 0.5, p(13), p(16)))))
    assert FULL_TREE == tab_shape(st)
    assert not resizes(st) and "WARN" not in proc.stderr
    pane_of = {a["name"]: a["pane_id"] for a in st["agents"]}
    assert {r: pane_of["mml-" + r] for r in FULL_PANES} == FULL_PANES
    assert (pane_of["mml-coder"], pane_of["mml-coder2"], pane_of["mml-coder3"]) == (p(11), p(12), p(13))
    assert (pane_of["mml-reviewer"], pane_of["mml-reviewer2"], pane_of["mml-reviewer3"]) == (p(14), p(15), p(16))
    # the roles sit in the right rects: the pane geometry the stub reports
    r = rects(st["tabs"]["w9:t1"], (0, 0, 187, 60))
    ro = {name: r[pane] for name, pane in pane_of.items() if pane in r}
    assert ro["mml-automater"][0] == ro["mml-orchestrator"][0] == 0 and ro["mml-orchestrator"][1] == 0 and ro["mml-automater"][1] == 30
    xs = [ro[n][0] for n in ("mml-coder", "mml-coder2", "mml-coder3")]
    assert 0 < xs[0] < xs[1] < xs[2]
    for coder, reviewer in (("mml-coder", "mml-reviewer"), ("mml-coder2", "mml-reviewer2"), ("mml-coder3", "mml-reviewer3")):
        assert ro[reviewer][0] == ro[coder][0] and ro[coder][1] == 0 and ro[reviewer][1] == ro[coder][3] == 30
    check_geometry(st, 2, [2, 2, 2])
    # the stored ratio of every split is its expected one
    assert [round(c["r"], 4) for c in (st["tabs"]["w9:t1"], st["tabs"]["w9:t1"]["b"], st["tabs"]["w9:t1"]["b"]["b"])] == [0.25, 0.3333, 0.5]
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder2", "mml-coder3", "mml-reviewer", "mml-reviewer2", "mml-reviewer3"]
    # reviewer3 is a reviewer: started with the reviewer's Codex flags, renamed, briefed with the "Reviewer brief"
    (start1,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer"]]
    (start3,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer3"]]
    assert opt(start3, "--kind") == "codex" and opt(start3, "--pane") == p(16)
    assert start3[start3.index("--") + 1:] == start1[start1.index("--") + 1:]
    prompts3 = [c[3] for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer3"]]
    assert prompts3[0] == "/rename MML Reviewer 3" and "'Reviewer brief'" in prompts3[1] and len(prompts3) == 2
    split3 = splits_of(st)[5]
    assert opt(split3, "--cwd") == str(tmp_path / "main") and opt(split3, "--env") == "MML_ROLE=reviewer"
    assert "reviewer3=w9:p16" in proc.stderr and "mml-reviewer3 briefed" in proc.stderr


# the documented shape when one member of a lane is out: the partner stays alone in its column, full height
@pytest.mark.parametrize("what,env,flags,tree", [
    ("MML_REVIEWER3=0", {}, dict(reviewer3=False),
     ("right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, "w9:p11", "w9:p14"), ("right", 0.5, ("down", 0.5, "w9:p12", "w9:p15"), "w9:p13")))),
    ("MML_REVIEWER2=0", {}, dict(reviewer2=False),
     ("right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, "w9:p11", "w9:p14"), ("right", 0.5, "w9:p12", ("down", 0.5, "w9:p13", "w9:p15"))))),
    ("MML_CODER2=0", {"MML_CODER2": "0"}, {},
     ("right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, "w9:p11", "w9:p14"), ("right", 0.5, "w9:p12", ("down", 0.5, "w9:p13", "w9:p15"))))),
    ("MML_CODER3=0", {"MML_CODER3": "0"}, {},
     ("right", 0.25, LEFT, ("right", 0.3333, ("down", 0.5, "w9:p11", "w9:p14"), ("right", 0.5, ("down", 0.5, "w9:p12", "w9:p15"), "w9:p13")))),
])
def test_a_missing_lane_member_leaves_its_partner_alone_in_the_column(tmp_path, what, env, flags, tree):
    kwargs = dict(reviewer2=True, reviewer3=True)
    kwargs.update(flags)
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", env_extra=env, **kwargs)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == tree
    assert not resizes(st) and "WARN: layout" not in proc.stderr
    present = dict(coder2=env.get("MML_CODER2") != "0", coder3=env.get("MML_CODER3") != "0",
                   reviewer2=kwargs["reviewer2"], reviewer3=kwargs["reviewer3"])
    expected_tree, panes = lane_layout(LEFT, **present)
    assert tab_shape(st) == expected_tree
    assert {a["name"][4:]: a["pane_id"] for a in st["agents"] if a["name"] not in ("mml-orchestrator", "mml-automater")} == panes
    check_geometry(st, 2, [2, 2, 1] if what in ("MML_REVIEWER3=0", "MML_CODER3=0") else [2, 1, 2])
    assert "w9:p50" not in closes(st)


def test_a_lane_with_neither_member_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, automater="same", coder3="ok", reviewer3=True,
                        env_extra={"MML_CODER2": "0"})  # coder2 and reviewer2 are both out
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == lane_layout(LEFT, coder3=True, reviewer3=True)[0] == (
        "right", 0.3333, LEFT, ("right", 0.5, ("down", 0.5, "w9:p11", "w9:p13"), ("down", 0.5, "w9:p12", "w9:p14")))
    check_geometry(st, 2, [2, 2])


@pytest.mark.parametrize("scenario", [
    {"start_fail_names": ["mml-reviewer3"]},                                 # the start fails outright
    {"start_failures3": [{"code": "agent_not_running"}] * 3},                # a self-update on every attempt
    {"brief_fail_names": ["mml-reviewer3"]},                                 # /rename (and the brief) time out
    {"rename_ignore": {"mml-reviewer3": 99}},                                # the title never changes
], ids=["start", "self-update-bound", "rename", "title"])
def test_reviewer3_failure_is_not_fatal(tmp_path, scenario):
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", reviewer2=True, reviewer3=True, **scenario)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer3: " in proc.stderr and "(non-fatal)" in proc.stderr
    assert "WARN: mml-reviewer3 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not closes(st)  # the EXIT trap closed nothing: the run is a success
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder", "mml-coder2", "mml-coder3", "mml-reviewer", "mml-reviewer2", "mml-automater"} <= names
    assert "mml-reviewer briefed" in proc.stderr and "mml-reviewer2 briefed" in proc.stderr and "team setup complete" in proc.stderr
    assert "mml-reviewer3 w9:p16" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the next run closes the pane
    assert tab_shape(st) == FULL_TREE
    if "rename_ignore" in scenario:
        assert len([c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer3"] and "/rename" in c[3]]) == 3
        assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer3"] and "/rename" not in c[3]]


def test_reviewer3_is_accepted_only_once_its_title_is_observed(tmp_path):
    proc, st = run_team(tmp_path, reviewer3=True, rename_ignore={"mml-reviewer3": 2})
    assert proc.returncode == 0, proc.stderr
    renames = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer3"] and "/rename" in c[3]]
    assert len(renames) == 3 and proc.stderr.count('title is not "MML Reviewer 3" after /rename') == 2
    assert next(a for a in st["agents"] if a["name"] == "mml-reviewer3")["terminal_title_stripped"] == "MML Reviewer 3 | MML1"
    assert 'mml-reviewer3 title is "MML Reviewer 3"' in proc.stderr and "mml-reviewer3 briefed" in proc.stderr


def test_reviewer3_gets_the_same_self_update_retry_and_stale_name_handling(tmp_path):
    proc, st = run_team(tmp_path, reviewer3=True, start_failures3=[{"code": "agent_not_running"}])
    assert proc.returncode == 0, proc.stderr
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer3"]]) == 2
    (tmp_path / "b").mkdir()
    proc, st = run_team(tmp_path / "b", reviewer3=True,
                        start_failures3=[{"code": "agent_name_taken", "holder": "own", "stale": True}])
    assert proc.returncode == 0, proc.stderr
    assert clears(st) == [["agent", "rename", "w9:p12", "--clear"]]  # reviewer3 alone in lane 3: top of column 1
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer3"]]) == 2


def test_a_reviewer_failure_is_still_fatal_with_reviewer3_on(tmp_path):
    proc, st = run_team(tmp_path, reviewer3=True, start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0 and "FAILED:" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer3"]]
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13"}


def test_reviewer3_can_be_switched_off_and_its_pane_and_record_are_then_left_alone(tmp_path):
    proc, st = run_team(tmp_path, reviewer3=True, env_extra={"MML_REVIEWER3": "0"}, extra_agents=[("mml-reviewer3", "w9:p70")],
                        orphans=[("mml-reviewer3", "w9:p70", "term_70"), ("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "mml-reviewer3 disabled (MML_REVIEWER3=0)" in proc.stderr
    assert "w9:p70" not in closes(st) and "w9:p999" in closes(st)  # a real orphan is still closed
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer3"]]
    assert "leaving recorded mml-reviewer3 pane w9:p70 alone (mml-reviewer3 is not part of this run)" in proc.stderr
    assert "mml-reviewer3 w9:p70 term_70\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_a_stale_reviewer3_pane_from_a_previous_run_is_closed_and_replaced(tmp_path):
    # a pane named mml-reviewer3 sits in our tab (right of the orchestrator and the automater) and the state file knows
    # another one: both are closed before the layout is built, the automater is parked and put back as usual
    proc, st = run_team(tmp_path, automater="same", coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        extra_agents=[("mml-reviewer3", "w9:p70")], extra_in_tab=True,
                        orphans=[("mml-reviewer3", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing existing mml-reviewer3 pane w9:p70" in proc.stderr
    assert "closing orphaned mml-reviewer3 pane w9:p999" in proc.stderr
    assert {"w9:p70", "w9:p999"} <= set(closes(st))
    assert "is not alone below the orchestrator" not in proc.stderr
    assert tab_shape(st) == FULL_TREE and list(st["tabs"]) == ["w9:t1"]
    assert [a["pane_id"] for a in st["agents"] if a["name"] == "mml-reviewer3"] == ["w9:p16"]
    assert "w9:p70" not in st["panes"] and "w9:p50" not in closes(st)


# ---- an automater that lost its agent name

def test_an_unnamed_automater_pane_is_renamed_and_lands_below_the_orchestrator(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater", reviewer3=True)
    assert proc.returncode == 0, proc.stderr
    assert ["agent", "rename", "w9:p50", "mml-automater"] in st["calls"]
    assert "pane w9:p50 is an unnamed \"MML Automater\" in our tab; renamed it mml-automater" in proc.stderr
    assert any(a["name"] == "mml-automater" and a["pane_id"] == "w9:p50" for a in st["agents"])
    assert "w9:p50" not in closes(st) and "building the layout without it" not in proc.stderr
    assert tab_shape(st) == lane_layout(LEFT, reviewer3=True)[0]
    assert list(st["tabs"]) == ["w9:t1"]
    out_, *_, back = [c for c in st["calls"] if c[:2] == ["pane", "move"]]
    assert out_[:3] == ["pane", "move", "w9:p50"] and "--new-tab" in out_  # parked while the columns were split off ...
    assert (opt(back, "--tab"), opt(back, "--target-pane"), opt(back, "--split")) == ("w9:t1", "w9:p1", "down")  # ... and put back
    assert "w9:p50" not in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_the_rename_happens_before_any_worker_is_closed_or_created(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater")
    assert proc.returncode == 0, proc.stderr
    calls = st["calls"]
    i = calls.index(["agent", "rename", "w9:p50", "mml-automater"])
    assert i < min(k for k, c in enumerate(calls) if c[:2] in (["pane", "split"], ["pane", "move"]))


@pytest.mark.parametrize("title", ["Something Else", "MML Automater 2", "mml automater", "MML Automater |"])
def test_an_unnamed_pane_with_another_title_is_not_renamed(tmp_path, title):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed=title)
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "mml-automater" in c]
    assert "no mml-automater agent; building the layout without it" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "move"]]
    assert "w9:p50" not in closes(st) and "w9:p50" in st["panes"]
    assert tab_shape(st) == ("down", 0.5, ("right", 0.5, "w9:p1", COLUMN2), "w9:p50")  # the user's pane stays where it is


def test_an_unnamed_automater_pane_in_another_tab_is_not_renamed(tmp_path):
    proc, st = run_team(tmp_path, automater="other", automater_unnamed="MML Automater")
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "mml-automater" in c]
    assert st["tabs"]["w9:t2"] == "w9:p50" and "w9:p50" not in closes(st)


def test_two_unnamed_automater_panes_are_ambiguous_and_none_is_renamed(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: 2 unnamed \"MML Automater\" panes in our tab" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "mml-automater" in c]
    assert {"w9:p50", "w9:p71"} <= set(st["panes"]) and not {"w9:p50", "w9:p71"} & set(closes(st))


def test_a_named_automater_is_left_as_it_is_even_with_an_unnamed_lookalike(tmp_path):
    proc, st = run_team(tmp_path, automater="same", extra_unnamed=[("w9:p71", "MML Automater")])
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "mml-automater" in c]
    assert "w9:p71" in st["panes"] and "w9:p71" not in closes(st)


# ---- the adoption looks every candidate up afresh and fails closed (.team/m7-teamrv3-r2-task.md)

def adopted(st):
    return [c for c in st["calls"] if c[:2] == ["agent", "rename"] and "mml-automater" in c]


def test_a_candidate_that_became_named_after_the_listing_is_not_renamed(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        name_on_get={"w9:p50": "unrelated-session"})
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st) and "unrelated-session" in [a["name"] for a in st["agents"]]
    assert "no mml-automater agent; building the layout without it" in proc.stderr
    assert "w9:p50" in st["panes"] and "w9:p50" not in closes(st)


def test_a_named_since_candidate_does_not_block_adopting_the_other_unnamed_one(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")], name_on_get={"w9:p71": "unrelated-session"})
    assert proc.returncode == 0, proc.stderr
    assert adopted(st) == [["agent", "rename", "w9:p50", "mml-automater"]]


@pytest.mark.parametrize("mode", ["fail_other", "no_result", "empty_result", "no_agent_name", "agent_not_object",
                                  "agent_null", "name_number", "invalid_json", "null_name"])
def test_a_failed_or_malformed_agent_lookup_of_another_candidate_renames_nothing(tmp_path, mode):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")], agent_get_modes={"w9:p71": mode})
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st)
    assert "WARN: could not tell whether unnamed pane w9:p71 is the \"MML Automater\"" in proc.stderr
    assert "team setup complete" in proc.stderr
    assert {"w9:p50", "w9:p71"} <= set(st["panes"]) and not {"w9:p50", "w9:p71"} & set(closes(st))


def test_a_failed_pane_lookup_of_another_candidate_renames_nothing(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")], pane_get_fails=["w9:p71"])
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st)
    assert "WARN: could not tell whether unnamed pane w9:p71 is the \"MML Automater\"" in proc.stderr
    assert "team setup complete" in proc.stderr
    assert {"w9:p50", "w9:p71"} <= set(st["panes"]) and not {"w9:p50", "w9:p71"} & set(closes(st))


def test_a_failed_lookup_of_the_only_candidate_renames_nothing(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater", pane_get_fails=["w9:p50"])
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st) and "WARN: could not tell whether unnamed pane w9:p50" in proc.stderr


def test_a_candidate_with_a_wrong_title_is_a_confirmed_non_match_not_unknown(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "Something Else")])
    assert proc.returncode == 0, proc.stderr
    assert adopted(st) == [["agent", "rename", "w9:p50", "mml-automater"]]
    assert "could not tell whether" not in proc.stderr


# ---- raw field types are validated before any default (.team/m7-teamrv3-r3-task.md): otherwise valid answers with one bad field

TERM_BAD = ["DELETE", "", None, False, 7, "term_other"]


@pytest.mark.parametrize("bad", TERM_BAD, ids=repr)
@pytest.mark.parametrize("where", ["agent", "pane"])
def test_a_missing_or_bad_terminal_id_of_the_only_candidate_renames_nothing(tmp_path, where, bad):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        **{where + "_fields": {"w9:p50": {"terminal_id": bad}}})
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st) and "WARN: could not tell whether unnamed pane w9:p50" in proc.stderr
    assert "w9:p50" in st["panes"] and "w9:p50" not in closes(st)


@pytest.mark.parametrize("bad", ["DELETE", "", None, False, 7, ["x"], {}], ids=repr)
def test_a_bad_title_of_another_candidate_is_unknown_and_renames_nothing(tmp_path, bad):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")],
                        agent_fields={"w9:p71": {"terminal_title_stripped": bad}})
    assert proc.returncode == 0, proc.stderr
    if bad == "":  # an empty string is a string: a confirmed non-match, so the other candidate is adopted
        assert adopted(st) == [["agent", "rename", "w9:p50", "mml-automater"]]
        return
    assert not adopted(st)
    assert "WARN: could not tell whether unnamed pane w9:p71 is the \"MML Automater\"" in proc.stderr
    assert "team setup complete" in proc.stderr


@pytest.mark.parametrize("bad", ["", False, True, 7, ["x"], {}], ids=repr)
def test_a_bad_name_of_the_only_candidate_is_unknown_and_renames_nothing(tmp_path, bad):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        agent_fields={"w9:p50": {"name": bad}})
    assert proc.returncode == 0, proc.stderr
    assert not adopted(st) and "WARN: could not tell whether unnamed pane w9:p50" in proc.stderr


@pytest.mark.parametrize("name", ["DELETE", None], ids=repr)
def test_an_absent_or_null_name_is_unnamed_and_adopted(tmp_path, name):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        agent_fields={"w9:p50": {"name": name}})
    assert proc.returncode == 0, proc.stderr
    assert adopted(st) == [["agent", "rename", "w9:p50", "mml-automater"]]
    assert "could not tell whether" not in proc.stderr


def test_a_named_candidate_with_a_nonempty_name_is_a_confirmed_non_match(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_unnamed="MML Automater",
                        extra_unnamed=[("w9:p71", "MML Automater")], agent_fields={"w9:p71": {"name": "other"}})
    assert adopted(st) == [["agent", "rename", "w9:p50", "mml-automater"]]
    assert "could not tell whether" not in proc.stderr

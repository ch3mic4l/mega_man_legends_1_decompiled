"""Tests for tools/team.sh: the reviewer-start retry logic (.team/team-retry-r1-task.md) and the
retired mml-automater (never touched, never a host) and the grid layout (.team/teamlayout-r1-task.md, .team/team-grid-r1-task.md,
.team/m7-cycle-r1-task.md).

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

Layout scenario: `automater` ("same"|"other"|None) puts a (retired) mml-automater agent in our tab (below the
orchestrator, or beside it with `automater_below=False`), in another tab, or nowhere; `third_pane` adds an
unrelated pane to our tab. Each tab is a tree of splits (leaves are pane ids), like herdr's: `pane split` splits
one pane (there is deliberately no `pane move`: a call to it is `stub_unhandled` and fails the run), `pane layout` reports the rects of a 187x60 area and every split's rect, direction and stored ratio,
and `pane resize` validates its arguments and, like herdr, moves the nearest enclosing split along the resize axis by a
signed ratio delta (right/down +, left/up -); `resize_fails` fails it, `resize_noop` makes it succeed without changing
anything. `ratio_override` maps the index of a `pane split` call (0 = the coder's) to the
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

Lane 6 (m7-workq1): `coder6` ("ok"|"missing"|"not_worktree"|"wrong_branch", worktree $HOME/MML1-lane6 on `lane6`) and `reviewer6` (both default
off, as above: MML_CODER6=0 / MML_REVIEWER6=0) enable the "MML Lane 6" tab, built like lane 5's with coder6 on the left and reviewer6 on the right.

Lane 5 (m7-teamlane5): `coder5` ("ok"|"missing"|"not_worktree"|"wrong_branch", worktree $HOME/MML1-swfix on `swfix`), `reviewer4` /
`reviewer5` (default off, like `reviewer2`; the harness sets MML_CODER5=0 / MML_REVIEWER4=0 / MML_REVIEWER5=0 unless asked, so the
older cases build no lane 5) enable the "MML Lane 5" tab. `lane5_hand` (agent names) makes the tab by hand first: panes w9:p70.. in tab
w9:t5, labelled, no state record; `lane5_foreign` ("shell"|"agent") puts a pane that is not ours (w9:p79) into it (and makes the tab
if `lane5_hand` is empty); `lane5_second_tab` adds a second tab with the label; `own_tab_label` labels the orchestrator's own tab.
The stub models `tab list` (labels, per workspace), `tab create` (a root pane per new tab, w9:t101..) and herdr's closing of a tab with its
last pane; `tab_list_mode` ("fail"|"invalid"), `tab_create_fails` and `tab_create_mode` ("no_terminal"|"wrong_label"|"no_root_pane"|"no_root_pane_extra")
break them. `close_fail_panes` makes `pane close` of those panes fail. `other_ws` adds a tab of another workspace (w8:t1, labelled
"MML Lane 5", with the shell pane w8:p5); `move_pane` ({"pane", "on_agent_get", "to_tab"}) moves a pane to another tab as the n-th
`agent get` of it arrives (`pane get` answers the tab and workspace it is in). `last_pane` is what herdr does when the last pane of a tab
is closed: "drops" the tab (default: the assumption the script was written for), "keeps" it empty with its label, or "refuses" the close.

Cases: a reviewer brief that fails agent_not_found restarts Codex in our pane and re-briefs, but only when the
name is truly unheld; otherwise (or after the attempt bound) it dies. agent_name_taken held by our own pane recovers; held by another pane dies (and never clears
the other pane's name); agent_not_running and unrelated errors behave as before; retries stay bounded.
"""

import bisect
import json
import os
import re
import shutil
import subprocess
import sys
import textwrap
import time
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
TEAM_SH = REPO / "tools" / "team.sh"

HANG = 600     # seconds; only a guard against a script that never ends (a run under load took over 60)

STUB = textwrap.dedent(
    r'''
    #!/usr/bin/env python3
    import json, os, sys, time

    state_path = os.environ["STUB_STATE"]
    st = json.load(open(state_path))
    args = sys.argv[1:]
    st["calls"].append(args)
    st.setdefault("raw_calls", []).append(args)  # `calls` shows a prompt's target by the agent name registered there; this is what was typed

    def save():
        new = state_path + ".%d" % os.getpid()  # renamed into place: a reader, or a kill in the middle, never finds half a file
        with open(new, "w") as f:
            json.dump(st, f)
        os.replace(new, state_path)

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
        "no_terminal_id": '{"result":{"agents":[{"pane_id":"w9:p999","name":"other"}]}}',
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
        if n is None:  # a tab kept with no pane left (scenario last_pane="keeps")
            return []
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
    mv = st.get("move_pane")
    if mv and cmd == ["agent", "get"] and args[2] == mv["pane"]:
        # scenario: the user moves this pane to another tab (maybe of another workspace) as its `on_agent_get`-th agent read arrives
        mv["seen"] = mv.get("seen", 0) + 1
        if mv["seen"] == mv["on_agent_get"]:
            p_ = mv["pane"]
            src = tab_of(p_)
            st["tabs"][src] = remove(st["tabs"][src], p_)
            if st["tabs"][src] is None:
                del st["tabs"][src]
                st["tab_labels"].pop(src, None)
            to = mv["to_tab"]
            st["tabs"][to] = {"d": "right", "r": 0.5, "a": st["tabs"][to], "b": p_} if to in st["tabs"] else p_
    if cmd == ["agent", "get"] and args[2] in st["agent_get_modes"]:
        mode = st["agent_get_modes"][args[2]]
        if mode == "fail_other":
            fail("internal_error")
        save()
        print({"no_result": "{}", "empty_result": '{"result":{}}', "no_agent_name": '{"result":{"agent":{}}}',
               "agent_not_object": '{"result":{"agent":"mml-coder"}}', "agent_null": '{"result":{"agent":null}}',
               "name_number": '{"result":{"agent":{"name":7}}}', "invalid_json": "not json",
               "null_name": '{"result":{"agent":{"pane_id":"PANE","name":null,"terminal_title_stripped":"zsh"}}}'}[mode].replace("PANE", args[2]))
        sys.exit(0)
    elif cmd == ["agent", "get"]:
        a = by_target(args[2])
        if not a:
            if args[2] in st["flip_on_agent_get"]:  # (a pane that hosts no agent yet is replaced just after this read)
                st["panes"][args[2]] = st["flip_on_agent_get"].pop(args[2])
            fail("agent_not_found")
        if args[2] in st["name_on_get"]:  # the agent is registered under this name just before it is read
            a["name"] = st["name_on_get"][args[2]]
        # herdr omits the name of an unnamed agent here too (as in the list)
        # a registered agent's record carries its session title, as the real herdr's does (m7-cycle r4: no title is no evidence)
        rec = {"terminal_title_stripped": "agent " + a["pane_id"]}
        rec.update({k: v for k, v in a.items() if k not in ("unnamed_listed",) and not (k == "name" and not v)})
        if args[2] in st["flip_on_agent_get"]:  # the pane is replaced by another terminal right after this read
            st["panes"][a["pane_id"]] = st["flip_on_agent_get"].pop(args[2])
        out({"agent": override(rec, st["agent_fields"].get(args[2]))})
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
    elif cmd == ["pane", "list"] and st.get("pane_list_mode"):
        save()
        print({"invalid_json": "not json", "no_terminal_id": '{"result":{"panes":[{"pane_id":"w9:p1"}]}}',
               "number_ids": '{"result":{"panes":[{"pane_id":7,"terminal_id":8}]}}', "panes_object": '{"result":{"panes":{}}}',
               "null_entry": '{"result":{"panes":[null]}}', "missing_panes": '{"result":{}}'}[st["pane_list_mode"]])
        sys.exit(0)
    elif cmd == ["pane", "list"]:
        out({"panes": [{"pane_id": p, "terminal_id": t, "tab_id": tab_of(p)} for p, t in st["panes"].items()]})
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
        if p not in st["panes"]:
            fail("pane_not_found")
        rec = override({"pane_id": p, "terminal_id": st["panes"][p], "tab_id": tab_of(p), "workspace_id": st["tab_ws"].get(tab_of(p), "w9"),
                        "terminal_title_stripped": "pane " + p}, st["pane_fields"].get(p))
        if st["untitled_left"].get(p, 0) > 0:  # scenario: a pane split a moment ago, its shell has not set a title yet
            st["untitled_left"][p] -= 1
            rec.pop("terminal_title_stripped", None)
            save()
        out({"pane": rec})
    elif cmd == ["pane", "layout"]:
        p = args[args.index("--pane") + 1]
        ol = st.get("on_layout")
        if ol and not st.get("on_layout_done"):  # scenario: what changes just before the first layout answer (m7-cycle r7)
            st["on_layout_done"] = True
            st["panes"].update(ol.get("panes", {}))
            st["agents"] += ol.get("agents", [])
        if p not in st["panes"]:
            fail("pane_not_found")
        tab = tab_of(p)
        panes, splits = [], []
        place(st["tabs"][tab], dict(AREA), panes, splits, "split_0")
        lay = {"area": dict(AREA), "panes": panes, "splits": splits, "tab_id": tab}
        ed = st["layout_edit"]
        if ed:  # scenario: what the layout answer gets wrong (m7-cycle r6)
            lay["panes"] = [override(q, ed.get("panes", {}).get(q["pane_id"])) for q in panes if q["pane_id"] not in ed.get("drop_panes", [])]
            lay["panes"] += ed.get("extra_panes", [])
            lay["splits"] = [override(q, ed.get("splits", {}).get(q["id"])) for q in splits]
            lay = override(lay, ed.get("top"))
            if "raw" in ed:
                save()
                print(ed["raw"])
                sys.exit(0)
        out({"layout": lay})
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
    elif cmd == ["tab", "list"]:
        if st["tab_list_mode"] == "fail":
            fail("internal_error")
        if st["tab_list_mode"] == "invalid":
            save()
            print('{"result":{"tabs":[{"tab_id":"w9:t77"}]}}')
            sys.exit(0)
        ws = args[args.index("--workspace") + 1] if "--workspace" in args else None
        out({"tabs": [{"tab_id": t_, "workspace_id": st["tab_ws"].get(t_, "w9"), "label": st["tab_labels"].get(t_, "1"), "number": i + 1,
                       "pane_count": len(leaves(tree)), "focused": False, "agent_status": "idle"}
                      for i, (t_, tree) in enumerate(st["tabs"].items()) if ws in (None, st["tab_ws"].get(t_, "w9"))]})
    elif cmd == ["tab", "create"]:
        flags = {a_: args[i + 1] for i, a_ in enumerate(args) if a_.startswith("--") and i + 1 < len(args) and not args[i + 1].startswith("--")}
        if flags.get("--workspace") != "w9" or "--label" not in flags:
            fail("invalid_args", " ".join(args))
        if st["tab_create_fails"]:
            fail("tab_create_failed", "simulated")
        st["next"] += 1
        pid, tid = "w9:p%d" % st["next"], "term_%d" % st["next"]
        st["ntab"] += 1
        tab = "w9:t%d" % st["ntab"]
        st["panes"][pid] = tid
        st["tabs"][tab] = pid
        st["tab_labels"][tab] = flags["--label"]
        root = {"pane_id": pid, "terminal_id": tid, "tab_id": tab}
        if st["tab_create_mode"] == "no_terminal":
            root.pop("terminal_id")
        if st["tab_create_mode"] == "no_root_pane":
            root = None
        if st["tab_create_mode"] == "no_root_pane_extra":  # no root pane in the answer, and a second pane in the new tab
            root = None
            st["next"] += 1
            st["panes"]["w9:p%d" % st["next"]] = "term_%d" % st["next"]
            st["tabs"][tab] = {"d": "right", "r": 0.5, "a": pid, "b": "w9:p%d" % st["next"]}
        label = "something else" if st["tab_create_mode"] == "wrong_label" else flags["--label"]
        out({"tab": {"tab_id": tab, "workspace_id": "w9", "label": label, "number": len(st["tabs"]), "pane_count": 1,
                     "focused": False, "agent_status": "unknown"}, "root_pane": root})
    elif cmd == ["pane", "close"]:
        if args[2] in st["close_fail_panes"]:
            fail("close_failed", "simulated")
        # scenario last_pane: what herdr does when the LAST pane of a tab is closed: "drops" the tab with it (the default, as the
        # live herdr is assumed to), "keeps" the tab empty (label and all), or "refuses" the close
        if st["last_pane"] == "refuses" and any(leaves(tree) == [args[2]] for tree in st["tabs"].values()):
            fail("cannot_close_last_pane", "simulated")
        st["panes"].pop(args[2], None)
        st["agents"] = [a for a in st["agents"] if a["pane_id"] != args[2]]
        for t_ in list(st["tabs"]):
            if st["tabs"][t_] is None:
                continue
            rest = remove(st["tabs"][t_], args[2])
            if rest is None and st["last_pane"] == "keeps":
                st["tabs"][t_] = None
            elif rest is None:
                del st["tabs"][t_]
                st["tab_labels"].pop(t_, None)
            else:
                st["tabs"][t_] = rest
        out({"type": "ok"})
    elif cmd == ["pane", "split"] and st["split_returns"] and st["split_returns"][0] is not None:
        pid = st["split_returns"].pop(0)  # scenario: the split "returns" an existing pane
        out({"pane": override({"pane_id": pid, "terminal_id": st["panes"][pid]}, st["split_fields"])})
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
        if st["fresh_untitled"]:
            st["untitled_left"][pid] = st["fresh_untitled"]
        target = args[args.index("--pane") + 1]
        ratio = float(args[args.index("--ratio") + 1]) if "--ratio" in args else 0.5
        ratio = st["ratio_override"].get(str(idx), ratio)
        t_ = tab_of(target)
        if t_ in st["tabs"]:
            st["tabs"][t_] = insert_beside(st["tabs"][t_], target, pid, args[args.index("--direction") + 1], ratio)
        out({"pane": override({"pane_id": pid, "terminal_id": tid}, st["split_fields"])})
    elif cmd == ["agent", "start"]:
        name = args[2]
        pane = args[args.index("--pane") + 1]
        if name in st["start_fail_names"]:
            fail("agent_start_failed", "simulated")
        if name in st["update_dialog"]:  # m7-teamheal1: Codex starts, registers, and shows its update dialog: blocked during startup
            st["update_dialog"].remove(name)
            st["agents"] = [a for a in st["agents"] if a["pane_id"] != pane]
            st["agents"].append({"name": name, "pane_id": pane, "terminal_id": st["panes"][pane], "terminal_title_stripped": "Codex"})
            st["dialog_panes"].append(pane)
            fail("agent_not_ready", "agent %s is blocked during startup and is not ready for prompts" % name)
        named = st["start_failures_named"].get(name)  # m7-teammix1: start failures of any other agent (a Codex coder)
        if name in ("mml-reviewer", "mml-reviewer2", "mml-reviewer3") or named:
            sc = named if named else st[{"mml-reviewer": "start_failures", "mml-reviewer2": "start_failures2", "mml-reviewer3": "start_failures3"}[name]]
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
    elif cmd == ["pane", "read"]:  # m7-teamheal1: what the pane shows (the Codex update dialog while it is up)
        if args[2] not in st["panes"]:
            fail("pane_not_found")
        save()
        print(st["dialog_text"] if args[2] in st["dialog_panes"] else "> codex ready")
        sys.exit(0)
    elif cmd == ["pane", "send-keys"]:
        if args[2] not in st["panes"]:
            fail("pane_not_found")
        if args[3:] == ["esc"] and args[2] in st["dialog_panes"] and not st["esc_ignored"]:
            st["dialog_panes"].remove(args[2])
        out({"type": "ok"})
    elif cmd == ["agent", "wait"]:
        if args[2] in st["dialog_panes"]:
            fail("timeout", "simulated: still blocked")
        out({"type": "ok"})
    elif cmd == ["agent", "prompt"]:
        # m7-cycle r6: prompts are addressed by pane id; the scenarios below key on the name registered there
        target = by_target(args[2])
        tname = target["name"] if target else None
        if tname:
            st["calls"][-1] = args[:2] + [tname] + args[3:]
        if tname in st["brief_fail_names"]:
            fail("agent_prompt_timeout", "simulated")
        if target is None:
            fail("agent_not_found", "agent target does not currently host an agent")
        if tname == "mml-reviewer" and "/rename" in args[3]:
            sc = st["prompt_failures"].pop(0) if st["prompt_failures"] else None
            if sc:
                fail(sc["code"])  # the dead process's registration stays as it was
        if tname == "mml-reviewer" and "/rename" not in args[3]:
            sc = st["brief_failures"].pop(0) if st["brief_failures"] else None
            if sc:
                pane = target["pane_id"]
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
        if tname == "mml-reviewer" and "Reviewer brief" in args[3]:  # scenario: what changes once the reviewer is briefed (the last step before step 7)
            for key, val in st["after_brief"].items():
                st[key] = dict(st[key], **val) if isinstance(st[key], dict) else val
        if st["rebind_name_on_prompt"] and not st.get("rebound"):  # scenario: the name now belongs to another pane
            st["rebound"] = True
            for q in st["agents"]:
                if q["name"] == st["rebind_name_on_prompt"]:
                    q["name"] = ""
            st["agents"].append({"name": st["rebind_name_on_prompt"], "pane_id": "w9:p999", "terminal_id": "term_999"})
        a = by_target(args[2])
        if a and args[3].startswith("/rename "):  # the title shows what /rename set, unless told to ignore it
            if st["rename_ignore"].get(a["name"], 0) > 0:
                st["rename_ignore"][a["name"]] -= 1
            else:
                a["terminal_title_stripped"] = args[3][len("/rename "):] + " | MML1"
        out({"ok": True})
    else:
        fail("stub_unhandled", " ".join(args))
    '''
).lstrip()


WORKTREES = {"coder": ("MML1-farmhits", "farmhits"), "coder2": ("MML1-decomp", "decomp"), "coder3": ("MML1-lane3", "lane3"), "coder4": ("MML1-lane4", "lane4"),
             "coder5": ("MML1-swfix", "swfix"), "coder6": ("MML1-lane6", "lane6")}


# What Codex shows at startup when a newer version is out (m7-teamheal1; the 2026-12-02 15:46 incident).
CODEX_UPDATE_DIALOG = """  ✨ Update available! 0.98.0 -> 0.99.0
  Release notes: https://github.com/openai/codex/releases/latest

› 1. Update now (runs `npm install -g @openai/codex`)
  2. Skip
  3. Skip until next version

  Press enter to continue"""


def make_worktree(tmp_path, kind, which="coder2"):
    """The project dir (a real git repo, `main`, made on first use) and, per `kind`, the worktree of coder `which`
    at $HOME/MML1-decomp (branch decomp), $HOME/MML1-lane3 (branch lane3), $HOME/MML1-lane4 (branch lane4) or
    $HOME/MML1-swfix (branch swfix)."""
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
             bad_origin=False, ratio_override=None, third_pane=False,
             coder2=None, coder3=None, coder4=None, reviewer2=False, start_failures2=(), start_fail_names=(), split_fails=(), extra_agents=(), brief_fail_names=(),
             cache_files=None,
             clear_failures=(), rename_ignore=None, reviewer3=False, start_failures3=(),
             automater_unnamed=None, extra_in_tab=False, extra_unnamed=(), name_on_get=None, pane_get_fails=(),
             agent_fields=None, pane_fields=None, bystander_title=None, list_mode=None, pane_list_mode=None, split_fields=None,
             flip_on_agent_get=None, after_brief=None, rebind_name_on_prompt=None, layout_edit=None, third_ratio=0.5, on_layout=None, fresh_untitled=0,
             coder5=None, reviewer4=False, reviewer5=False, lane5_hand=(), lane5_foreign=None, lane5_second_tab=False,
             tab_list_mode=None, tab_create_fails=False, tab_create_mode=None, own_tab_label=None, close_fail_panes=(), other_ws=False, move_pane=None, last_pane="drops",
             coder6=None, reviewer6=False, coder=None, profiles=None, start_failures_named=None, profiles_overlay=None,
             update_dialog=(), dialog_text=None, esc_ignored=False, bare_panes=()):
    stub_dir = tmp_path / "bin"
    stub_dir.mkdir()
    stub = stub_dir / "herdr"
    stub.write_text(STUB)
    stub.chmod(0o755)
    state = tmp_path / "state.json"
    agents = [{"name": own_name, "pane_id": "w9:p1", "terminal_id": "term_1"}]
    panes = {"w9:p1": "term_1", "w9:p999": "term_999"}
    tabs = {"w9:t1": "w9:p1"}
    if bystander_title:  # a named agent on w9:p999, in no tab, with this session title (the name check alone passes it)
        agents.append({"name": "bystander", "pane_id": "w9:p999", "terminal_id": "term_999",
                       "terminal_title_stripped": bystander_title})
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
        tabs["w9:t1"] = {"d": "right", "r": third_ratio, "a": tabs["w9:t1"], "b": "w9:p60"}
    for name, pane in extra_agents:  # existing agents on panes the stub already knows (e.g. a live coder2)
        panes[pane] = "term_" + pane.split("p")[-1]
        agents.append({"name": name, "pane_id": pane, "terminal_id": panes[pane]})
        if extra_in_tab:  # ... sitting in our tab, right of everything (a stale worker pane of a previous run)
            tabs["w9:t1"] = {"d": "right", "r": 0.5, "a": tabs["w9:t1"], "b": pane}
    for pane in bare_panes:  # panes that host no agent (a bare shell), in no tab (m7-teamheal1)
        panes[pane] = "term_" + pane.split("p")[-1]
    for pane, title in extra_unnamed:  # unnamed agent panes in our tab, with this session title
        panes[pane] = "term_" + pane.split("p")[-1]
        agents.append({"name": "", "pane_id": pane, "terminal_id": panes[pane], "unnamed_listed": True,
                       "terminal_title_stripped": title})
        tabs["w9:t1"] = {"d": "right", "r": 0.5, "a": tabs["w9:t1"], "b": pane}
    tab_labels = {"w9:t1": own_tab_label} if own_tab_label else {}
    if lane5_hand or lane5_foreign or lane5_second_tab:
        # a "MML Lane 5" tab made by hand (no state record): the named agents on panes w9:p70.. in herdr's arrangement (coder5 on
        # the left, reviewer4 over reviewer5 on the right), plus a pane that is not ours (lane5_foreign: "shell" or "agent") on its right
        ids = {}
        for k, nm in enumerate(lane5_hand):
            ids[nm] = "w9:p%d" % (70 + k)
            panes[ids[nm]] = "term_%d" % (70 + k)
            agents.append({"name": nm, "pane_id": ids[nm], "terminal_id": panes[ids[nm]]})
        r4, r5 = ids.get("mml-reviewer4"), ids.get("mml-reviewer5")
        col = {"d": "down", "r": 0.5, "a": r4, "b": r5} if r4 and r5 else (r4 or r5)
        tree = {"d": "right", "r": 0.5, "a": ids["mml-coder5"], "b": col} if ids.get("mml-coder5") and col else (ids.get("mml-coder5") or col)
        if lane5_foreign:
            panes["w9:p79"] = "term_79"
            if lane5_foreign == "agent":
                agents.append({"name": "someone", "pane_id": "w9:p79", "terminal_id": "term_79"})
            tree = {"d": "right", "r": 0.5, "a": tree, "b": "w9:p79"} if tree else "w9:p79"
        if tree:
            tabs["w9:t5"] = tree
            tab_labels["w9:t5"] = "MML Lane 5"
        if lane5_second_tab:  # another tab with the same label
            panes["w9:p78"] = "term_78"
            tabs["w9:t6"] = "w9:p78"
            tab_labels["w9:t6"] = "MML Lane 5"
    tab_ws = {}
    if other_ws:  # a tab of ANOTHER workspace (w8), labelled "MML Lane 5" too, holding a shell pane w8:p5 that is not ours
        panes["w8:p5"] = "term_805"
        tabs["w8:t1"] = "w8:p5"
        tab_labels["w8:t1"] = "MML Lane 5"
        tab_ws["w8:t1"] = "w8"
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
    if coder5:
        project, _ = make_worktree(tmp_path, coder5, "coder5")
    if coder6:
        project, _ = make_worktree(tmp_path, coder6, "coder6")
    if coder:  # mml-coder's own worktree, $HOME/MML1-farmhits on `farmhits` (m7-teammix1)
        project, _ = make_worktree(tmp_path, coder, "coder")
    if profiles is not None:  # config/team-profiles.yaml in the project dir (m7-teammix1); absent, team.sh uses its built-in lines
        (project / "config").mkdir(exist_ok=True)
        (project / "config" / "team-profiles.yaml").write_text(profiles)
    if profiles_overlay is not None:  # its untracked overlay of per-day choices (m7-cfgsplit1), named by the profile file's `overlay:` key
        (project / "config" / "local").mkdir(parents=True, exist_ok=True)
        (project / "config" / "local" / "team-profiles.local.yaml").write_text(profiles_overlay)
    state.write_text(json.dumps({
        "calls": [], "next": 10, "nsplit": 0, "panes": panes, "pane_tab": {}, "tabs": tabs,
        "agents": agents, "resize_fails": resize_fails, "split_returns": list(split_returns),
        "resize_noop": resize_noop, "agent_get_modes": agent_get_modes or {}, "bad_origin": bad_origin,
        "ratio_override": {str(k): v for k, v in (ratio_override or {}).items()},
        "start_fail_names": list(start_fail_names),
        "brief_fail_names": list(brief_fail_names),
        "split_fails": list(split_fails),
        "start_failures": list(start_failures), "start_failures2": list(start_failures2), "start_failures3": list(start_failures3),
        "start_failures_named": {k: list(v) for k, v in (start_failures_named or {}).items()}, "prompt_failures": list(prompt_failures),
        "brief_failures": list(brief_failures), "clear_failures": list(clear_failures),
        "rename_ignore": dict(rename_ignore or {}), "name_on_get": dict(name_on_get or {}),
        "pane_get_fails": list(pane_get_fails), "agent_fields": dict(agent_fields or {}),
        "pane_fields": dict(pane_fields or {}), "list_mode": list_mode, "list_pane": "w9:p1",
        "fresh_untitled": fresh_untitled, "untitled_left": {},
        "pane_list_mode": pane_list_mode, "split_fields": dict(split_fields or {}),
        "flip_on_agent_get": dict(flip_on_agent_get or {}), "after_brief": dict(after_brief or {}),
        "rebind_name_on_prompt": rebind_name_on_prompt, "layout_edit": layout_edit, "on_layout": on_layout,
        "tab_labels": tab_labels, "ntab": 100, "tab_list_mode": tab_list_mode, "tab_create_fails": tab_create_fails,
        "tab_create_mode": tab_create_mode, "close_fail_panes": list(close_fail_panes),
        "tab_ws": tab_ws, "move_pane": move_pane, "last_pane": last_pane,
        "update_dialog": list(update_dialog), "dialog_panes": [], "esc_ignored": esc_ignored,
        "dialog_text": dialog_text if dialog_text is not None else CODEX_UPDATE_DIALOG,
    }))
    env = {
        # the interpreter running the tests comes before the pyenv shims: the stub's `env python3` would otherwise start a
        # shim wrapper on every one of its (thousands of) calls, and a loaded box pushes the default-grid cases past the
        # 60 s subprocess limit
        "PATH": f"{stub_dir}:{os.path.dirname(sys.executable)}:{os.environ['PATH']}",
        "HOME": str(tmp_path),
        "XDG_CACHE_HOME": str(tmp_path / "cache"),
        "HERDR_ENV": "1",
        "HERDR_PANE_ID": "w9:p1",
        "CLAUDE_PROJECT_DIR": str(project),
        "STUB_STATE": str(state),
        "MML_TEAM_TITLE_SLEEP": "0",
        "MML_TEAM_PANE_SLEEP": "0",
        "MML_TEAM_REBUILD": "1",  # the cases below test the rebuild; the intact-team skip has its own tests at the end
    }
    if not reviewer2:
        env["MML_REVIEWER2"] = "0"
    if not reviewer3:
        env["MML_REVIEWER3"] = "0"
    if not coder5:  # lane 5 (coder5, reviewer4, reviewer5) is built only by the cases that ask for it, like reviewer2 / reviewer3
        env["MML_CODER5"] = "0"  # (a missing worktree would otherwise log a WARN in every older case)
    if not reviewer4:
        env["MML_REVIEWER4"] = "0"
    if not reviewer5:
        env["MML_REVIEWER5"] = "0"
    if not coder6:  # lane 6 (coder6, reviewer6; the tab "MML Lane 6") likewise
        env["MML_CODER6"] = "0"
    if not reviewer6:
        env["MML_REVIEWER6"] = "0"
    if env_extra:
        env.update(env_extra)
    (tmp_path / "env.json").write_text(json.dumps(env))
    proc = subprocess.run(["bash", str(TEAM_SH)], env=env, capture_output=True, text=True, timeout=HANG)
    return proc, json.loads(state.read_text())


def run_again(tmp_path, mutate):
    """Runs the script once more in the world the last run_team left (the same stub state and cache directory) after
    mutate(state) changed the stub's state: a later run of the same orchestrator."""
    state = tmp_path / "state.json"
    st = json.loads(state.read_text())
    mutate(st)
    state.write_text(json.dumps(st))
    env = json.loads((tmp_path / "env.json").read_text())
    proc = subprocess.run(["bash", str(TEAM_SH)], env=env, capture_output=True, text=True, timeout=HANG)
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


def reviewer_panes(st):
    """The panes `agent start mml-reviewer` was called for."""
    return {opt(c, "--pane") for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer"]}


def prompts(st, kind):
    """`agent prompt` calls to the reviewer's pane (prompts go by pane id since m7-cycle r6): kind "rename" (/rename)
    or "brief"."""
    panes = reviewer_panes(st) | {"mml-reviewer"}  # st["calls"] shows a prompt's target as the name registered there
    return [c for c in st["calls"] if c[:2] == ["agent", "prompt"] and c[2] in panes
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
    proc, st = run_team(tmp_path, brief_failures=[GONE] * 5)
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
LEFT = "w9:p1"                                                                # the orchestrator, alone in its column


# The lane layout (docs/team.md "Current setup"): one column per lane, the lane's coder with its reviewer under it
# (coder|reviewer, coder2|reviewer2, coder3|reviewer3; coder4 is in lane 5's tab since 2026-10-23); a lane with one member leaves it alone in its
# column, full height; a lane with neither is dropped. The column tops are created first (p11, p12, ... in column order),
# then the bottoms. `lane_layout` is the expected tree and the pane of each role, for the workers present.
def lane_layout(left, coder2=False, coder3=False, reviewer2=False, reviewer3=False):
    lanes = [("coder", "reviewer"), ("coder2" if coder2 else None, "reviewer2" if reviewer2 else None),
             ("coder3" if coder3 else None, "reviewer3" if reviewer3 else None)]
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


def test_automater_absent_builds_the_worker_column_right_of_the_orchestrator(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = moves_and_splits(st)
    assert opt(coder, "--pane") == "w9:p1" and opt(coder, "--direction") == "right" and opt(coder, "--ratio") == "0.5"
    assert opt(reviewer, "--pane") == "w9:p11" and opt(reviewer, "--direction") == "down" and opt(reviewer, "--ratio") == "0.5"
    assert tab_shape(st) == ("right", 0.5, "w9:p1", COLUMN2)
    assert not resizes(st)


def leaves_of(node):
    return [node] if isinstance(node, str) else leaves_of(node["a"]) + leaves_of(node["b"])


# (ratios the stub "stores" for the splits, expected resize pane, direction, amount); the stub's split indexes are
# 0 = coder (right of the orchestrator), 1 = the next worker, 2 = the last one
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.3}, "w9:p1", "right", 0.2),          # root split: orchestrator column too narrow
    ({0: 0.7}, "w9:p1", "left", 0.2),           # root split: too wide
    ({1: 0.7}, "w9:p11", "up", 0.2),            # coder over reviewer: coder too tall
    ({1: 0.25}, "w9:p11", "down", 0.25),        # coder too short
])
def test_off_ratio_is_resized(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount)
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)  # only the targeted split moved
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_several_off_splits_are_each_corrected(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.4, 1: 0.65})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 2
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert "WARN: layout" not in proc.stderr


def test_resize_that_changes_nothing_is_bounded_then_warns(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.25}, resize_noop=True)
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 8  # LAYOUT_PASSES
    assert "WARN: layout: splits are still off their expected ratios after 8 passes" in proc.stderr
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


def test_split_with_no_pane_at_its_origin_warns_and_does_not_resize(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.25}, bad_origin=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: split split_0 is off its expected ratio but no pane sits at its origin" in proc.stderr
    assert not resizes(st)


def test_ratio_within_tolerance_is_left_alone(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.505, 1: 0.49})
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st)


def test_resize_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.25}, resize_fails=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: herdr pane resize failed" in proc.stderr
    assert len(resizes(st)) == 1
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


# ---- coder2

def test_coder2_gets_a_column_of_its_own_and_its_worktree(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok")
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
    assert start[start.index("--") + 1:] == ["--model", "claude-opus-5-5", "--effort", "high", "-n", "MML Coder 2",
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
    proc, st = run_team(tmp_path, coder2="ok", ratio_override=override)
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
    proc, st = run_team(tmp_path, coder2=kind)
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
    proc, st = run_team(tmp_path, coder2="ok", start_fail_names=["mml-coder2"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder2 (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder2"]]  # nobody to brief
    assert {a["name"] for a in st["agents"]} >= {"mml-coder", "mml-reviewer"}
    assert "mml-coder2 w9:p12" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the next run closes the pane
    assert "w9:p12" not in closes(st)


def test_coder2_brief_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", brief_fail_names=["mml-coder2"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder2 (non-fatal)" in proc.stderr
    assert "mml-reviewer briefed" in proc.stderr and not closes(st)


def test_a_failure_closes_coder2_with_the_others_and_never_the_automater(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13"}
    assert tab_shape(st) == LEFT


def test_orphaned_coder2_pane_from_a_previous_run_is_closed(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", orphans=[("mml-coder2", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing orphaned mml-coder2 pane w9:p999" in proc.stderr and "w9:p999" in closes(st)


# ---- coder3 (the PC-port lane, worktree $HOME/MML1-lane3 on lane3), mirroring coder2

def test_coder3_gets_a_column_of_its_own_and_its_worktree(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok")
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
    assert start[start.index("--") + 1:] == ["--model", "claude-opus-5-5", "--effort", "high", "-n", "MML Coder 3",
                                            "--remote-control", "MML Coder 3"]
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]]
    assert "'Coder brief' and 'Coder 3 brief'" in brief[3] and str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    assert any(a["name"] == "mml-coder3" and a["pane_id"] == "w9:p12" for a in st["agents"])
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder3", "mml-reviewer"]
    assert "mml-coder3 will work in" in proc.stderr and "coder3=w9:p12" in proc.stderr and "coder2=<none>" in proc.stderr


def test_coder2_and_coder3_get_columns_of_their_own_after_the_coders(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok")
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


@pytest.mark.parametrize("coder2,coder3", LAYOUTS)
def test_the_grid_has_equal_panes_for_every_combination(tmp_path, coder2, coder3):
    proc, st = run_team(tmp_path, coder2=coder2, coder3=coder3)
    assert proc.returncode == 0, proc.stderr
    tree, _ = lane_layout(LEFT, coder2=coder2 is not None, coder3=coder3 is not None)
    assert tab_shape(st) == tree
    assert not resizes(st) and "WARN: layout" not in proc.stderr
    n = 2 + (coder2 is not None) + (coder3 is not None)
    assert len(splits_of(st)) == n
    check_geometry(st, 1, [2] + [1] * (n - 2))


# stored ratio of each split of the grid with coder2 and coder3 (reviewers 2 and 3 off) that herdr might get wrong -> the pane
# resized, the direction, the amount. The stub's split indexes are 0 = the coder (right of the orchestrator), 1 = coder2
# (right of the coder), 2 = coder3 (right of coder2), 3 = the reviewer (under the coder)
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.5}, "w9:p1", "left", 0.25),      # the orchestrator's column came out as a half, not a quarter
    ({0: 0.2}, "w9:p1", "right", 0.05),     # ... too narrow
    ({1: 0.8}, "w9:p11", "left", 0.4667),   # coder's column too wide against the other two
    ({1: 0.25}, "w9:p11", "right", 0.0833), # ... too narrow
    ({2: 0.2}, "w9:p12", "right", 0.3),     # coder2's column too narrow against coder3's
    ({3: 0.2}, "w9:p11", "down", 0.3),      # coder too short against the reviewer
])
def test_a_three_lane_grid_is_equalised(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount, abs=1e-3)
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True)[0]  # only the targeted split moved, back to its place
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_every_off_split_of_the_three_lane_grid_is_corrected(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok",
                        ratio_override={0: 0.5, 1: 0.8, 2: 0.2, 3: 0.2})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 4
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
    # a leftover automater beside us: the split that holds it is the user's; ours are still judged
    proc, st = run_team(tmp_path, automater="same", automater_below=False, coder2="ok", ratio_override={2: 0.7})
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)  # the coder/coder2 split only
    assert opt(resize, "--pane") == "w9:p11" and opt(resize, "--direction") == "up"
    root = st["tabs"]["w9:t1"]
    assert shape(root["b"]) == "w9:p50" and root["r"] == 0.5  # the user's split is as it was
    (tmp_path / "again").mkdir()
    proc, st = run_team(tmp_path / "again", third_pane=True, coder2="ok")
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st) and st["tabs"]["w9:t1"]["r"] == 0.5


@pytest.mark.parametrize("kind,warning", [
    ("missing", "does not exist"),
    ("not_worktree", "is not a worktree of this repository"),
    ("wrong_branch", "is on branch 'other', not lane3"),
])
def test_coder3_worktree_problems_build_the_team_without_it(tmp_path, kind, warning):
    proc, st = run_team(tmp_path, coder3=kind)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: " in proc.stderr and warning in proc.stderr and "without mml-coder3" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder3" in c]


def test_a_coder3_problem_leaves_coder2_in_the_team(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="wrong_branch")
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", start_fail_names=["mml-coder3"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder3 (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]]  # nobody to brief
    assert {a["name"] for a in st["agents"]} >= {"mml-coder", "mml-coder2", "mml-reviewer"}
    assert "mml-coder3 w9:p13" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the next run closes the pane
    assert "w9:p13" not in closes(st)


def test_coder3_brief_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", brief_fail_names=["mml-coder3"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder3 (non-fatal)" in proc.stderr
    assert "mml-reviewer briefed" in proc.stderr and not closes(st)


def test_a_failure_closes_coder3_with_the_others_and_never_the_automater(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok",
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", split_fails=[index])
    assert proc.returncode != 0
    assert f"FAILED: herdr pane split ({who})" in proc.stderr
    assert set(closes(st)) == created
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
                                       "mml-reviewer3", "mml-coder5", "mml-reviewer4", "mml-reviewer5", "mml-automater"])
def test_should_run_refuses_from_worker_panes(tmp_path, role_name):
    proc, st = run_team(tmp_path, own_name=role_name)
    assert proc.returncode == 0
    assert not splits_of(st)
    assert not closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"]]


# ---- coder4 (matching lane 4, worktree $HOME/MML1-lane4 on lane4) and reviewer2 (a second Codex reviewer)

# The panes of the larger grids. The tops of the columns are created first (p11 coder, p12 coder2 or the next lane, ...),
# then the seconds (the reviewers under their coders); see lane_layout.


def test_coder4_alone_gets_a_lane5_tab_of_its_own_and_its_worktree(tmp_path):
    # user 2026-10-23: coder4 is not in the main grid; with no coder5 and no reviewer4/5 the "MML Lane 5" tab is made for it alone
    proc, st = run_team(tmp_path, coder4="ok")
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = splits_of(st)
    assert opt(coder, "--cwd") == str(tmp_path / "main") and opt(coder, "--env") == "MML_ROLE=coder"
    assert (opt(reviewer, "--pane"), opt(reviewer, "--direction")) == ("w9:p11", "down")
    assert tab_shape(st) == MAIN_ONLY and not resizes(st)   # the main grid is what it is without coder4
    (create,) = tab_creates(st)
    assert create[2:] == ["--workspace", "w9", "--label", "MML Lane 5", "--cwd", str(tmp_path / "MML1-lane4"), "--env", "MML_ROLE=coder", "--no-focus"]
    assert set(st["tabs"]) == {"w9:t1", L5_TAB} and tab_shape(st, L5_TAB) == "w9:p13"   # coder4's pane is the tab's root, alone, full size
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder4"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p13"
    assert start[start.index("--") + 1:] == ["--model", "claude-opus-5-5", "--effort", "high", "-n", "MML Coder 4",
                                            "--remote-control", "MML Coder 4"]
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder4"]]
    assert "'Coder brief' and 'Coder 4 brief'" in brief[3] and str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-reviewer", "mml-coder4"]
    assert "mml-coder4 will work in" in proc.stderr and "coder4=w9:p13" in proc.stderr and "reviewer2=<none>" in proc.stderr
    assert "coder5=<none> reviewer4=<none> reviewer5=<none>" in proc.stderr.splitlines()[-1]


def test_the_full_team_with_coder4_has_coder4_in_the_lane5_tab_and_the_main_grid_unchanged(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True, reviewer3=True)
    assert proc.returncode == 0, proc.stderr
    # the main grid: three lane columns (the column tops first, then each pair's second pane), as without coder4
    splits = splits_of(st)[:6]
    assert [(opt(c, "--pane"), opt(c, "--direction"), opt(c, "--ratio")) for c in splits] == [
        ("w9:p1", "right", "0.25"), ("w9:p11", "right", "0.3333"), ("w9:p12", "right", "0.5"),
        ("w9:p11", "down", "0.5"), ("w9:p12", "down", "0.5"), ("w9:p13", "down", "0.5")]
    main = str(tmp_path / "main")
    assert [opt(c, "--cwd") for c in splits] == [main, str(tmp_path / "MML1-decomp"), str(tmp_path / "MML1-lane3"), main, main, main]
    tree, panes = lane_layout(LEFT, coder2=True, coder3=True, reviewer2=True, reviewer3=True)
    assert tab_shape(st) == tree and tree == FULL_TREE
    assert not resizes(st) and "WARN" not in proc.stderr
    for role, pane in panes.items():
        assert any(a["name"] == "mml-" + role and a["pane_id"] == pane for a in st["agents"]), role
    # coder4 is the root pane (p17, after the six main workers) of the Lane 5 tab, alone
    (create,) = tab_creates(st)
    assert opt(create, "--cwd") == str(tmp_path / "MML1-lane4") and opt(create, "--env") == "MML_ROLE=coder"
    assert tab_shape(st, L5_TAB) == "w9:p17" and agent_pane(st, "mml-coder4") == "w9:p17"
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-coder2", "mml-coder3", "mml-reviewer", "mml-reviewer2", "mml-reviewer3", "mml-coder4"]
    briefs = {c[2]: c[3] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]}
    assert "'Coder 4 brief'" in briefs["mml-coder4"] and "'Coder 3 brief'" not in briefs["mml-coder4"]
    for name in ("mml-reviewer2", "mml-reviewer3"):
        assert "'Reviewer brief'" in briefs[name] and briefs[name] == briefs["mml-reviewer"]
    check_geometry(st, 1, [2, 2, 2])


@pytest.mark.parametrize("reviewer2,reviewer3", [(False, False), (True, False), (False, True), (True, True)])
def test_coder2_coder3_coder4_trees(tmp_path, reviewer2, reviewer3):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=reviewer2, reviewer3=reviewer3)
    assert proc.returncode == 0, proc.stderr
    tree, panes = lane_layout("w9:p1", coder2=True, coder3=True, reviewer2=reviewer2, reviewer3=reviewer3)
    assert tab_shape(st) == tree  # no automater: a full-height orchestrator, and coder4 is not in this tab
    assert not resizes(st)
    # coder4 is the root of the Lane 5 tab, made after the main workers
    assert tab_shape(st, L5_TAB) == "w9:p%d" % (11 + len(panes)) and agent_pane(st, "mml-coder4") == "w9:p%d" % (11 + len(panes))


COMBOS = [(c2, c3, r2, r3) for c2 in (False, True) for c3 in (False, True) for r2 in (False, True) for r3 in (False, True)]


@pytest.mark.parametrize("coder2,coder3,reviewer2,reviewer3", COMBOS)
def test_the_lane_grid_has_equal_panes_in_order_for_every_combination(tmp_path, coder2, coder3, reviewer2, reviewer3):
    proc, st = run_team(tmp_path, coder2="ok" if coder2 else None, coder3="ok" if coder3 else None,
                        reviewer2=reviewer2, reviewer3=reviewer3)
    assert proc.returncode == 0, proc.stderr
    present = dict(coder2=coder2, coder3=coder3, reviewer2=reviewer2, reviewer3=reviewer3)
    tree, panes = lane_layout(LEFT, **present)
    n = len(panes)
    assert len(splits_of(st)) == n and not resizes(st) and "WARN: layout" not in proc.stderr  # (a missing worktree is a WARN)
    assert tab_shape(st) == tree
    by_pane = {a["pane_id"]: a["name"] for a in st["agents"]}
    assert {a["name"][len("mml-"):]: a["pane_id"] for a in st["agents"]
            if a["name"] != "mml-orchestrator"} == panes
    # read column by column, top to bottom: the lanes come in the order coder|reviewer, coder2|reviewer2, coder3|reviewer3
    rects_ = rects(st["tabs"]["w9:t1"], (0, 0, 187, 60))
    ordered = [by_pane[p][len("mml-"):] for p in sorted((p for p in rects_ if p not in ("w9:p1", "w9:p50")),
                                                       key=lambda p: (rects_[p][0], rects_[p][1]))]
    expected = [m for lane in (("coder", "reviewer"), ("coder2", "reviewer2"), ("coder3", "reviewer3")) for m in lane if m in panes]
    assert ordered == expected
    lanes = [len([m for m in lane if m in panes]) for lane in (("coder", "reviewer"), ("coder2", "reviewer2"), ("coder3", "reviewer3"))]
    check_geometry(st, 1, [k for k in lanes if k])


# the stub's split indexes for the default team (coder2, coder3, reviewer2 and reviewer3 on): 0 coder (right of the
# orchestrator), 1 coder2, 2 coder3, 3 reviewer, 4 reviewer2, 5 reviewer3 (under the tops p11, p12, p13).
@pytest.mark.parametrize("override,pane,direction,amount", [
    ({0: 0.5}, "w9:p1", "left", 0.25),          # the orchestrator's column came out as a half, not a quarter
    ({0: 0.1}, "w9:p1", "right", 0.15),
    ({1: 0.8}, "w9:p11", "left", 0.4667),       # the coder's column too wide: 1 of 3 columns
    ({2: 0.2}, "w9:p12", "right", 0.3),         # coder2's column too narrow: 1 of 2
    ({3: 0.7}, "w9:p11", "up", 0.2),            # coder too tall against the reviewer
    ({4: 0.3}, "w9:p12", "down", 0.2),          # coder2 too short against reviewer2
    ({5: 0.9}, "w9:p13", "up", 0.4),            # coder3 too tall against reviewer3
])
def test_the_default_grid_is_equalised(tmp_path, override, pane, direction, amount):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        ratio_override=override)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount, abs=1e-3)
    assert tab_shape(st) == FULL_TREE
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_every_off_split_of_the_default_grid_is_corrected(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        ratio_override={0: 0.5, 1: 0.8, 2: 0.2, 3: 0.7, 4: 0.3, 5: 0.9})
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 6
    assert tab_shape(st) == FULL_TREE
    assert "WARN: layout" not in proc.stderr


@pytest.mark.parametrize("kind,warning", [
    ("missing", "does not exist"),
    ("not_worktree", "is not a worktree of this repository"),
    ("wrong_branch", "is on branch 'other', not lane4"),
])
def test_coder4_worktree_problems_build_the_team_without_it(tmp_path, kind, warning):
    proc, st = run_team(tmp_path, coder4=kind)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: " in proc.stderr and warning in proc.stderr and "without mml-coder4" in proc.stderr
    assert tab_shape(st) == ("right", 0.5, LEFT, COLUMN2)
    assert not [c for c in st["calls"] if "mml-coder4" in c] and not tab_creates(st)   # no lane-5 tab for a coder4 that is out


def test_a_coder4_problem_leaves_the_others_in_the_team(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="wrong_branch", reviewer2=True)
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder4" in proc.stderr and "without mml-coder2" not in proc.stderr
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder2", "mml-coder3", "mml-reviewer2"} <= names and "mml-coder4" not in names
    # three lanes: coder/reviewer, coder2/reviewer2, coder3 alone in the last column, full height
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True, reviewer2=True)[0] and not tab_creates(st)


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
    assert any(a["name"] == "mml-coder4" and a["pane_id"] == "w9:p13" for a in st["agents"])   # the Lane 5 tab's root, after coder (p11) and reviewer (p12)


def test_coder4_start_and_brief_failures_are_not_fatal(tmp_path):
    # a lane-5 worker (user 2026-10-23): its pane is closed at once when the agent did not start, so no empty slot (and, being alone, no empty tab) is left
    proc, st = run_team(tmp_path, coder4="ok", start_fail_names=["mml-coder4"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder4 (non-fatal)" in proc.stderr and "WARN: mml-coder4 did not start; closing its new pane w9:p13" in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder4"]]
    assert closes(st) == ["w9:p13"] and "w9:p13" not in st["panes"] and set(st["tabs"]) == {"w9:t1"}
    assert "mml-coder4" not in (tmp_path / "cache" / "mml-team.panes").read_text() and "coder4=<none>" in proc.stderr.splitlines()[-1]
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0
    assert set(closes(st)) == {"w9:p11", "w9:p12", "w9:p13", "w9:p14", "w9:p15", "w9:p16"}
    assert tab_shape(st) == LEFT


@pytest.mark.parametrize("index,who,created", [
    (1, "coder2", {"w9:p11"}),
    (3, "reviewer", {"w9:p11", "w9:p12", "w9:p13"}),
    (4, "reviewer2", {"w9:p11", "w9:p12", "w9:p13", "w9:p14"}),
])
def test_a_failed_split_of_the_full_grid_closes_what_the_run_created(tmp_path, index, who, created):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        split_fails=[index])
    assert proc.returncode != 0
    assert f"FAILED: herdr pane split ({who})" in proc.stderr
    assert set(closes(st)) == created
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
    proc, st = run_team(tmp_path, reviewer2=True)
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
    assert start1[start1.index("--") + 1:] == ["-m", "gpt-6.1-sol", "-c", "model_reasoning_effort=medium",
                                               "-c", "model_auto_compact_token_limit=150000", "-c", "service_tier=default",
                                               "--disable", "fast_mode"]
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True, **scenario)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer2: " in proc.stderr and "(non-fatal)" in proc.stderr
    assert "WARN: mml-reviewer2 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not closes(st)  # the EXIT trap closed nothing: the run is a success
    # everything else is up, and the next run finds reviewer2's pane through the state file
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder", "mml-coder2", "mml-coder3", "mml-coder4", "mml-reviewer"} <= names
    assert "mml-reviewer briefed" in proc.stderr and "team setup complete" in proc.stderr
    assert "mml-reviewer2 w9:p15" in (tmp_path / "cache" / "mml-team.panes").read_text()
    assert tab_shape(st) == lane_layout(LEFT, coder2=True, coder3=True, reviewer2=True)[0]
    assert agent_pane(st, "mml-coder4") == "w9:p16" and tab_shape(st, L5_TAB) == "w9:p16"   # coder4: the Lane 5 tab's root


def _calls_of(st, name):
    # prompts show the name registered at the target; reads are by pane id
    panes = {a["pane_id"] for a in st["agents"] if a["name"] == name}
    return [(i, c) for i, c in enumerate(st["calls"])
            if (c[2:3] == [name] and c[:2] == ["agent", "prompt"]) or (c[2:3] and c[2] in panes and c[:2] == ["agent", "get"])]


def test_reviewer2_is_accepted_only_once_its_title_is_observed(tmp_path):
    proc, st = run_team(tmp_path, reviewer2=True)
    assert proc.returncode == 0, proc.stderr
    calls = _calls_of(st, "mml-reviewer2")
    kinds = [("rename" if c[0] == "agent" and c[1] == "prompt" and "/rename" in c[3] else
              "brief" if c[1] == "prompt" else "get") for _, c in calls]
    collapsed = [k for i, k in enumerate(kinds) if i == 0 or k != kinds[i - 1]]  # the guard reads before each write too
    assert collapsed == ["get", "rename", "get", "brief"]  # read back before the brief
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True,
                        rename_ignore={"mml-reviewer2": 99})
    assert proc.returncode == 0, proc.stderr
    renames = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" in c[3]]
    assert len(renames) == 3  # TITLE_RENAMES, then it gives up
    assert 'WARN: mml-reviewer2: mml-reviewer2: session title is still not "MML Reviewer 2"' in proc.stderr
    assert "WARN: mml-reviewer2 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-reviewer2"] and "/rename" not in c[3]]  # not briefed
    assert not closes(st) and "mml-reviewer briefed" in proc.stderr and "team setup complete" in proc.stderr
    assert "mml-reviewer2 w9:p15" in (tmp_path / "cache" / "mml-team.panes").read_text()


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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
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
    assert ro["mml-orchestrator"] == (0, 0, ro["mml-orchestrator"][2], 60)  # the orchestrator: top-left, full height
    xs = [ro[n][0] for n in ("mml-coder", "mml-coder2", "mml-coder3")]
    assert 0 < xs[0] < xs[1] < xs[2]
    for coder, reviewer in (("mml-coder", "mml-reviewer"), ("mml-coder2", "mml-reviewer2"), ("mml-coder3", "mml-reviewer3")):
        assert ro[reviewer][0] == ro[coder][0] and ro[coder][1] == 0 and ro[reviewer][1] == ro[coder][3] == 30
    check_geometry(st, 1, [2, 2, 2])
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
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", env_extra=env, **kwargs)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == tree
    assert not resizes(st) and "WARN: layout" not in proc.stderr
    present = dict(coder2=env.get("MML_CODER2") != "0", coder3=env.get("MML_CODER3") != "0",
                   reviewer2=kwargs["reviewer2"], reviewer3=kwargs["reviewer3"])
    expected_tree, panes = lane_layout(LEFT, **present)
    assert tab_shape(st) == expected_tree
    assert {a["name"][4:]: a["pane_id"] for a in st["agents"] if a["name"] != "mml-orchestrator"} == panes
    check_geometry(st, 1, [2, 2, 1] if what in ("MML_REVIEWER3=0", "MML_CODER3=0") else [2, 1, 2])
    assert "w9:p50" not in closes(st)


def test_a_lane_with_neither_member_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, coder3="ok", reviewer3=True,
                        env_extra={"MML_CODER2": "0"})  # coder2 and reviewer2 are both out
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == lane_layout(LEFT, coder3=True, reviewer3=True)[0] == (
        "right", 0.3333, LEFT, ("right", 0.5, ("down", 0.5, "w9:p11", "w9:p13"), ("down", 0.5, "w9:p12", "w9:p14")))
    check_geometry(st, 1, [2, 2])


@pytest.mark.parametrize("scenario", [
    {"start_fail_names": ["mml-reviewer3"]},                                 # the start fails outright
    {"start_failures3": [{"code": "agent_not_running"}] * 3},                # a self-update on every attempt
    {"brief_fail_names": ["mml-reviewer3"]},                                 # /rename (and the brief) time out
    {"rename_ignore": {"mml-reviewer3": 99}},                                # the title never changes
], ids=["start", "self-update-bound", "rename", "title"])
def test_reviewer3_failure_is_not_fatal(tmp_path, scenario):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True, **scenario)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer3: " in proc.stderr and "(non-fatal)" in proc.stderr
    assert "WARN: mml-reviewer3 could not be brought up (non-fatal)" in proc.stderr and "FAILED" not in proc.stderr
    assert not closes(st)  # the EXIT trap closed nothing: the run is a success
    names = {a["name"] for a in st["agents"]}
    assert {"mml-coder", "mml-coder2", "mml-coder3", "mml-reviewer", "mml-reviewer2"} <= names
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
    # a pane named mml-reviewer3 sits in our tab (right of the orchestrator) and the state file knows
    # another one: both are closed before the layout is built
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True,
                        extra_agents=[("mml-reviewer3", "w9:p70")], extra_in_tab=True,
                        orphans=[("mml-reviewer3", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr
    assert "closing existing mml-reviewer3 pane w9:p70" in proc.stderr
    assert "closing orphaned mml-reviewer3 pane w9:p999" in proc.stderr
    assert {"w9:p70", "w9:p999"} <= set(closes(st))
    assert tab_shape(st) == FULL_TREE and list(st["tabs"]) == ["w9:t1"]
    assert [a["pane_id"] for a in st["agents"] if a["name"] == "mml-reviewer3"] == ["w9:p16"]
    assert "w9:p70" not in st["panes"]


# ---- the retired automater (tools/session_cycle.py replaced it): never touched, only reported; never a team.sh host

def automater_calls(st):
    """Calls that would park, move, rename or close the automater pane (w9:p50)."""
    return [c for c in st["calls"] if c[:2] == ["pane", "move"] or (c[:2] in (["pane", "close"], ["agent", "rename"]) and "w9:p50" in c)]


@pytest.mark.parametrize("kwargs", [
    {"automater": "same"},                                          # named, directly below the orchestrator
    {"automater": "same", "automater_below": False},                # ... or beside it
    {"automater": "other"},                                         # ... or in another tab
    {"automater": "same", "automater_unnamed": "MML Automater"},    # lost its name (a Herdr restart), the title is left
])
def test_a_leftover_automater_is_reported_and_never_touched(tmp_path, kwargs):
    proc, st = run_team(tmp_path, **kwargs)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: pane w9:p50 is the retired mml-automater" in proc.stderr and "never closing it" in proc.stderr
    assert not automater_calls(st)  # nothing parked, moved, renamed (even if unnamed) or closed
    assert "w9:p50" in st["panes"] and any(a["pane_id"] == "w9:p50" for a in st["agents"])
    assert "w9:p50" not in (tmp_path / "cache" / "mml-team.panes").read_text()
    assert [a["name"] for a in st["agents"] if a["pane_id"] == "w9:p50"] in (["mml-automater"], [""])
    # the team is built regardless
    assert {"mml-coder", "mml-reviewer"} <= {a["name"] for a in st["agents"]}


def test_without_an_automater_there_is_no_warning_and_nothing_is_moved(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    assert "retired" not in proc.stderr and "WARN: pane" not in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "move"]]


def test_the_orchestrator_is_alone_in_its_column_at_full_height(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", reviewer2=True, reviewer3=True)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == FULL_TREE and FULL_TREE[2] == "w9:p1"
    panes = check_geometry(st, 1, [2, 2, 2])
    assert panes["w9:p1"][3] == 60


@pytest.mark.parametrize("title", ["MML Automater", "MML Coder", "MML Coder 2", "MML Coder 3", "MML Coder 5", "MML Reviewer", "MML Reviewer 2",
                                   "MML Reviewer 3", "MML Reviewer 4", "MML Reviewer 5"])
@pytest.mark.parametrize("own_name", ["", "mml-orchestrator"])
def test_a_pane_titled_as_a_worker_never_runs_the_script(tmp_path, title, own_name):
    # 2026-10-17: the automater lost its agent name in a Herdr restart, its SessionStart hook ran team.sh and it built
    # the columns around itself. The title is read with `pane get`, which answers even for an unregistered agent.
    proc, st = run_team(tmp_path, own_name=own_name, pane_fields={"w9:p1": {"terminal_title_stripped": title}})
    assert proc.returncode == 0
    assert not splits_of(st) and not closes(st)
    assert not [c for c in st["calls"] if c[:2] in (["agent", "rename"], ["pane", "move"])]


@pytest.mark.parametrize("title", ["MML Orchestrator", "Claude Code", "", "orchestrator MML Coder"])
def test_other_titles_still_run_the_script(tmp_path, title):
    proc, st = run_team(tmp_path, pane_fields={"w9:p1": {"terminal_title_stripped": title}})
    assert proc.returncode == 0, proc.stderr
    assert len(splits_of(st)) == 2


def test_a_fresh_pane_without_a_title_yet_is_read_again(tmp_path):
    # live 2026-10-18: a pane split a moment ago answers `pane get` without terminal_title_stripped until its shell sets
    # one; the next split off it must wait for the title instead of refusing (the team was left with one bare pane)
    proc, st = run_team(tmp_path, fresh_untitled=3)
    assert proc.returncode == 0, proc.stderr
    assert "team setup complete" in proc.stderr
    assert len(splits_of(st)) == 2
    assert not st["untitled_left"] or all(n == 0 for n in st["untitled_left"].values())


def test_a_pane_that_never_gets_a_title_is_unknown(tmp_path):
    proc, st = run_team(tmp_path, fresh_untitled=10**6)
    assert proc.returncode != 0
    assert "identity lookup for pane" in proc.stderr and "writing nothing" in proc.stderr
    assert len(splits_of(st)) == 1
    assert not any(c[:2] == ["agent", "start"] for c in st["calls"])


def test_a_failed_title_lookup_refuses_to_run(tmp_path):
    proc, st = run_team(tmp_path, pane_get_fails=["w9:p1"])
    assert proc.returncode == 0
    assert "could not confirm our own pane's identity" in proc.stderr
    assert not splits_of(st) and not closes(st)


@pytest.mark.parametrize("fields", [{"terminal_title_stripped": "MML Automater"}])
def test_an_orphan_record_whose_pane_is_titled_as_the_automater_is_not_closed(tmp_path, fields):
    # the automater without its name: a stale record's pane id now denotes it, and `agent get` shows only the title
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], bystander_title=fields["terminal_title_stripped"])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


def test_the_cleanup_trap_never_closes_a_pane_titled_as_the_automater(tmp_path):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        bystander_title="MML Automater")
    assert proc.returncode != 0
    assert "cleanup: run failed" in proc.stderr and "never closing it" in proc.stderr
    assert "w9:p999" not in closes(st)


# ---- m7-cycle r2: the title of a pane is read even when its agent is not registered

def test_an_orphan_record_whose_unregistered_pane_is_titled_as_the_automater_is_not_closed(tmp_path):
    # w9:p999 hosts no registered agent (`agent get` says agent_not_found) but `pane get` shows the restored title
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")],
                        pane_fields={"w9:p999": {"terminal_title_stripped": "MML Automater"}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr
    assert any(c[:3] == ["pane", "get", "w9:p999"] for c in st["calls"])  # its title was inspected


def test_the_cleanup_trap_never_closes_an_unregistered_pane_titled_as_the_automater(tmp_path):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        pane_fields={"w9:p999": {"terminal_title_stripped": "MML Automater"}})
    assert proc.returncode != 0
    assert "cleanup: run failed" in proc.stderr and "never closing it" in proc.stderr
    assert "w9:p999" not in closes(st)


def test_an_unusable_title_lookup_keeps_the_orphan_pane(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], pane_get_fails=["w9:p999"])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


def test_an_unusable_title_lookup_keeps_the_pane_in_the_cleanup_trap(tmp_path):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}], pane_get_fails=["w9:p999"])
    assert proc.returncode != 0
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


def test_an_unregistered_pane_titled_as_the_automater_is_reported_and_never_touched(tmp_path):
    proc, st = run_team(tmp_path, pane_fields={"w9:p999": {"terminal_title_stripped": "MML Automater"}})
    assert proc.returncode == 0, proc.stderr
    assert "WARN: pane w9:p999 is the retired" in proc.stderr and "not registered" in proc.stderr
    assert "w9:p999" not in closes(st)


def test_a_pane_whose_title_cannot_be_read_is_reported_as_unchecked(tmp_path):
    proc, st = run_team(tmp_path, pane_get_fails=["w9:p999"])
    assert proc.returncode == 0, proc.stderr
    assert "could not read the title of pane w9:p999" in proc.stderr


# ---- m7-cycle r3: the title field must exist and be a string (a missing, null, false or numeric one is no evidence)

BAD_TITLES = ["DELETE", None, False, 0, 7]


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_an_orphan_record_with_a_missing_or_non_string_title_keeps_its_pane(tmp_path, title):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")],
                        pane_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_the_cleanup_trap_keeps_a_pane_with_a_missing_or_non_string_title(tmp_path, title):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        pane_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode != 0
    assert "cleanup: run failed" in proc.stderr and "never closing it" in proc.stderr
    assert "w9:p999" not in closes(st)


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_the_inventory_warns_for_a_pane_with_a_missing_or_non_string_title(tmp_path, title):
    proc, st = run_team(tmp_path, pane_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode == 0, proc.stderr
    assert "could not read the title of pane w9:p999" in proc.stderr
    assert "w9:p999" not in closes(st)


# ---- m7-cycle r4: one validated title for every identity check (the whole class, not two lines)

@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
@pytest.mark.parametrize("own_name", ["", "mml-orchestrator"])
def test_startup_with_malformed_own_title_metadata_does_nothing(tmp_path, title, own_name):
    # a worker that lost its name and has no usable title could be a restarted worker: it must not act as the orchestrator
    # (the review's reproduction: an existing mml-coder on w9:p999 was closed and two worker panes were created)
    proc, st = run_team(tmp_path, own_name=own_name, extra_agents=[("mml-coder", "w9:p999")],
                        pane_fields={"w9:p1": {"terminal_title_stripped": title}})
    assert proc.returncode == 0
    assert "could not confirm our own pane's identity" in proc.stderr
    assert not splits_of(st) and not closes(st)
    assert not [c for c in st["calls"] if c[:2] in (["agent", "rename"], ["pane", "move"], ["agent", "start"], ["pane", "close"], ["pane", "split"])]


def test_startup_with_an_empty_own_title_still_runs(tmp_path):
    proc, st = run_team(tmp_path, pane_fields={"w9:p1": {"terminal_title_stripped": ""}})
    assert proc.returncode == 0, proc.stderr
    assert len(splits_of(st)) == 2


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_an_orphan_record_whose_agent_has_an_unusable_title_keeps_its_pane(tmp_path, title):
    # the pane title is fine but the registered agent's record has none: the guard reads both and fails closed
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], bystander_title="whatever",
                        agent_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_the_cleanup_trap_keeps_a_pane_whose_agent_has_an_unusable_title(tmp_path, title):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}], bystander_title="whatever",
                        agent_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode != 0
    assert "w9:p999" not in closes(st) and "never closing it" in proc.stderr


# ---- m7-cycle r5: one strict parser per herdr record kind; unknown always means keep the pane / do not close / refuse

NOTHING_HAPPENS = (["agent", "rename"], ["pane", "move"], ["agent", "start"], ["pane", "close"], ["pane", "split"])
BAD_IDS = ["DELETE", None, "", 7, False]
BAD_IDS_NAMES = ["missing", "null", "empty", "number", "false"]


def nothing_was_built(st):
    return not splits_of(st) and not closes(st) and not [c for c in st["calls"] if c[:2] in NOTHING_HAPPENS]


# finding 1: the name-based pass closes only a pane whose identity a fresh lookup proves, and never the automater or us

def test_a_named_worker_on_a_pane_titled_as_the_automater_is_not_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")],
                        pane_fields={"w9:p999": {"terminal_title_stripped": "MML Automater"}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and "never closing it" in proc.stderr
    assert not splits_of(st)  # the run stops before it builds a second team beside it


def test_a_named_worker_whose_agent_is_titled_as_the_automater_is_not_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")],
                        agent_fields={"w9:p999": {"terminal_title_stripped": "MML Automater"}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and not splits_of(st)


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_a_named_worker_on_a_pane_with_an_unusable_title_is_not_closed(tmp_path, title):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], pane_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and not splits_of(st)


@pytest.mark.parametrize("title", BAD_TITLES, ids=["missing", "null", "false", "zero", "number"])
def test_a_named_worker_whose_agent_has_an_unusable_title_is_not_closed(tmp_path, title):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], agent_fields={"w9:p999": {"terminal_title_stripped": title}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and not splits_of(st)


def test_a_stale_registry_entry_on_our_own_pane_is_never_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p1")])  # `agent list` says mml-coder is on the orchestrator's pane
    assert proc.returncode != 0 and "w9:p1" not in closes(st) and "skipping our own pane" in proc.stderr
    assert "w9:p1" in st["panes"] and not splits_of(st)


def test_a_named_worker_whose_pane_now_has_another_terminal_is_not_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], pane_fields={"w9:p999": {"terminal_id": "term_reused"}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and "no longer matches" in proc.stderr and not splits_of(st)


@pytest.mark.parametrize("bad", BAD_IDS + ["w9:pOTHER"], ids=BAD_IDS_NAMES + ["other"])
def test_a_named_worker_whose_fresh_pane_record_has_no_matching_pane_id_is_not_closed(tmp_path, bad):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], pane_fields={"w9:p999": {"pane_id": bad}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and not splits_of(st)


def test_a_named_worker_that_is_proven_ours_is_still_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" in closes(st) and "existing mml-coder: closed w9:p999" in proc.stderr


# finding 2: the own agent record must be well formed, a name must be a string

@pytest.mark.parametrize("mode", ["no_result", "empty_result", "agent_null", "agent_not_object", "name_number", "no_agent_name", "invalid_json"])
@pytest.mark.parametrize("own_name", ["", "mml-orchestrator"])
def test_a_malformed_own_agent_record_refuses_and_closes_nothing(tmp_path, mode, own_name):
    proc, st = run_team(tmp_path, own_name=own_name, extra_agents=[("mml-coder", "w9:p999")], agent_get_modes={"w9:p1": mode})
    assert proc.returncode == 0
    assert "could not confirm our own pane's identity" in proc.stderr
    assert nothing_was_built(st)


@pytest.mark.parametrize("bad", [False, 7, ["mml-coder"], {"a": 1}], ids=["false", "number", "array", "object"])
@pytest.mark.parametrize("own_name", ["", "mml-orchestrator", "mml-coder"])
def test_an_own_name_that_is_not_a_string_refuses_whatever_the_real_name_was(tmp_path, bad, own_name):
    proc, st = run_team(tmp_path, own_name=own_name, extra_agents=[("mml-coder", "w9:p999")], agent_fields={"w9:p1": {"name": bad}})
    assert proc.returncode == 0
    assert "could not confirm our own pane's identity" in proc.stderr
    assert nothing_was_built(st)


@pytest.mark.parametrize("bad", BAD_IDS[:-1] + ["w9:pOTHER"], ids=BAD_IDS_NAMES[:-1] + ["other"])
def test_an_own_agent_record_without_our_pane_id_refuses(tmp_path, bad):
    proc, st = run_team(tmp_path, agent_fields={"w9:p1": {"pane_id": bad}})
    assert proc.returncode == 0 and "could not confirm our own pane's identity" in proc.stderr and nothing_was_built(st)


@pytest.mark.parametrize("fields", [{"name": None}, {"name": "DELETE"}], ids=["null", "absent"])
def test_an_own_name_that_is_null_or_absent_is_an_unnamed_agent_and_runs(tmp_path, fields):
    proc, st = run_team(tmp_path, agent_fields={"w9:p1": fields})
    assert proc.returncode == 0, proc.stderr
    assert len(splits_of(st)) == 2


# finding 3: an orphan's pane and terminal are re-read immediately before the close

def test_an_orphans_terminal_that_changed_after_the_list_keeps_the_pane(tmp_path):
    # the pane list (discovery) still says term_999, the fresh `pane get` before the close says another terminal
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], pane_fields={"w9:p999": {"terminal_id": "term_reused"}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "no longer matches" in proc.stderr


@pytest.mark.parametrize("bad", BAD_IDS + ["w9:pOTHER"], ids=BAD_IDS_NAMES + ["other"])
def test_an_orphans_fresh_pane_record_must_carry_its_pane_id(tmp_path, bad):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], pane_fields={"w9:p999": {"pane_id": bad}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st)


@pytest.mark.parametrize("bad", ["DELETE", None, "", 7], ids=["missing", "null", "empty", "number"])
def test_an_orphans_fresh_terminal_id_must_be_a_nonempty_string(tmp_path, bad):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], pane_fields={"w9:p999": {"terminal_id": bad}})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st)


@pytest.mark.parametrize("line", [("mml-coder", "w9:p999", "")], ids=["no terminal"])
def test_a_state_file_record_without_all_three_fields_is_dropped_not_acted_on(tmp_path, line):
    proc, st = run_team(tmp_path, orphans=[line])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "unusable record" in proc.stderr


@pytest.mark.parametrize("mode", ["invalid_json", "no_terminal_id", "number_ids", "panes_object", "null_entry", "missing_panes"])
def test_an_unusable_pane_list_closes_no_orphan_and_keeps_its_record(tmp_path, mode):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], pane_list_mode=mode)
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "the pane list is unusable" in proc.stderr
    assert "mml-coder w9:p999 term_999\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


# finding 8: creation, registry/list reads and failure cleanup all take identities from the strict parsers

@pytest.mark.parametrize("bad", ["DELETE", None, "", 7, False], ids=["missing", "null", "empty", "number", "false"])
def test_the_cleanup_trap_keeps_a_pane_whose_fresh_record_has_no_usable_pane_id(tmp_path, bad):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        pane_fields={"w9:p999": {"pane_id": bad}})
    assert proc.returncode != 0
    assert "w9:p999" not in closes(st)


def test_the_cleanup_trap_keeps_a_pane_whose_fresh_record_is_for_another_pane(tmp_path):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        pane_fields={"w9:p999": {"pane_id": "w9:pDIFFERENT"}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st)


@pytest.mark.parametrize("bad", ["DELETE", None, "", 7], ids=["missing", "null", "empty", "number"])
def test_the_cleanup_trap_keeps_a_pane_whose_fresh_terminal_id_is_unusable(tmp_path, bad):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}],
                        pane_fields={"w9:p999": {"terminal_id": bad}})
    assert proc.returncode != 0 and "w9:p999" not in closes(st)


def test_a_proven_pane_is_still_closed_by_the_cleanup_trap(tmp_path):
    proc, st = run_team(tmp_path, split_returns=[None, "w9:p999"], start_failures=[{"code": "agent_start_failed"}])
    assert proc.returncode != 0 and "w9:p999" in closes(st) and "cleanup: closed w9:p999" in proc.stderr


@pytest.mark.parametrize("bad", [7, None, "", "DELETE"], ids=["number", "null", "empty", "missing"])
def test_a_split_answer_with_an_unusable_terminal_id_stops_the_run_and_records_nothing(tmp_path, bad):
    # (the review: a numeric terminal id 7 at the split was recorded as the string "7" and later matched by a lookup)
    proc, st = run_team(tmp_path, split_fields={"terminal_id": bad}, pane_fields={"w9:p10": {"terminal_id": 7}})
    assert proc.returncode != 0 and "could not parse" in proc.stderr
    assert not closes(st)
    assert not (tmp_path / "cache" / "mml-team.panes").read_text().strip()


@pytest.mark.parametrize("bad", [7, None, "", "DELETE"], ids=["number", "null", "empty", "missing"])
def test_a_split_answer_with_an_unusable_pane_id_stops_the_run(tmp_path, bad):
    proc, st = run_team(tmp_path, split_fields={"pane_id": bad})
    assert proc.returncode != 0 and "could not parse" in proc.stderr and not closes(st)


def test_a_split_answer_naming_our_own_pane_stops_the_run(tmp_path):
    proc, st = run_team(tmp_path, split_fields={"pane_id": "w9:p1"})
    assert proc.returncode != 0 and "is our own pane" in proc.stderr and not closes(st)


@pytest.mark.parametrize("mode", ["no_pane_id", "no_terminal_id", "empty_pane_id", "number_pane_id", "number_name", "string_entry", "null_entry", "empty_object",
                                  "missing_agents", "agents_object", "agents_null", "invalid_json"])
def test_an_unusable_agent_list_closes_nothing_and_stops_the_run(tmp_path, mode):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], list_mode=mode)
    assert proc.returncode != 0 and "unusable answer" in proc.stderr
    assert not closes(st) and not splits_of(st)


def test_two_agents_holding_one_name_stop_the_run_without_closing_either(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999"), ("mml-coder", "w9:p998")])
    assert proc.returncode != 0 and "more than one agent holds the name mml-coder" in proc.stderr
    assert not closes(st)


# ---- m7-cycle r6: one guarded write path -------------------------------------------------------------------------
# Every herdr call that changes anything is made by herdr_write, addressed by pane id, after a fresh strict read of
# that pane. The cases are the eight reproductions of .team/m7-cycle-r5-review.md.

WRITE_VERBS = {("pane", "close"), ("pane", "split"), ("pane", "resize"), ("agent", "start"), ("agent", "prompt"), ("agent", "rename"),
               ("agent", "send-keys"), ("agent", "send-text"), ("pane", "move"), ("tab", "create"), ("pane", "send-keys")}


def raw_writes(st):
    """(index, call) of every write in the raw call log (what was typed, prompt targets as pane ids)."""
    return [(i, c) for i, c in enumerate(st["raw_calls"]) if tuple(c[:2]) in WRITE_VERBS]


def write_target(call):
    if call[:2] == ["tab", "create"]:  # made through our own pane (the guard reads it first)
        return "w9:p1"
    if call[:2] in (["agent", "start"],) or call[:2] in (["pane", "split"], ["pane", "resize"]):
        return opt(call, "--pane")
    return call[2]


def assert_every_write_follows_a_read_of_its_pane(st):
    """The stub's call log: each write is immediately preceded by `pane get <the pane it targets>` (and that by an agent
    read of it), by pane id."""
    writes = raw_writes(st)
    assert writes
    for i, c in writes:
        target = write_target(c)
        assert re.fullmatch(r"w9:p\d+", target), f"write {c} is not addressed by a pane id"
        assert st["raw_calls"][i - 1] == ["pane", "get", target], f"write {c} is not preceded by a pane get of {target}: {st['raw_calls'][i - 1]}"
        assert st["raw_calls"][i - 2] == ["agent", "get", target], f"write {c} has no agent read of {target} before the pane read"


def test_every_write_follows_a_fresh_read_of_its_pane_by_pane_id(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", reviewer2=True, ratio_override={0: 0.25})
    assert proc.returncode == 0, proc.stderr
    assert_every_write_follows_a_read_of_its_pane(st)
    verbs = {tuple(c[:2]) for _, c in raw_writes(st)}
    assert {("pane", "split"), ("pane", "resize"), ("agent", "start"), ("agent", "prompt"), ("agent", "rename")} <= verbs


def test_every_write_follows_a_fresh_read_with_closes_and_the_failure_trap(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], orphans=[("mml-reviewer", "w9:p998", "term_998")],
                        brief_failures=[{"code": "agent_prompt_timeout"}])
    assert proc.returncode != 0
    assert any(c[:2] == ["pane", "close"] for _, c in raw_writes(st))
    assert_every_write_follows_a_read_of_its_pane(st)


def test_the_orchestrators_own_renames_follow_a_fresh_read_of_our_pane(tmp_path):
    proc, st = run_team(tmp_path, after_brief={"agent_fields": {"w9:p1": {"name": "claude"}}})
    assert proc.returncode == 0, proc.stderr
    renames = [c for _, c in raw_writes(st) if c[:3] == ["agent", "rename", "w9:p1"]]
    assert len(renames) == 2 and "orchestrator name was lost" in proc.stderr and "re-applied" in proc.stderr
    assert_every_write_follows_a_read_of_its_pane(st)


def _script_lines():
    return (TEAM_SH).read_text().splitlines()


# The only herdr calls team.sh may make outside herdr_write (m7-cycle r9: an allowlist, not a list of writes): reads. Each entry is
# used by the script (test_every_allowed_herdr_read_is_used checks it), so the list cannot grow ahead of the script.
# m7-teamheal1: `pane read` (is the Codex update dialog shown?) and `agent wait` (idle after the Esc) change nothing either.
HERDR_READS = {("pane", "get"), ("pane", "list"), ("pane", "layout"), ("agent", "get"), ("agent", "list"), ("tab", "list"),
               ("pane", "read"), ("agent", "wait")}
HERDR_GLOBAL_OPTIONS = {"--session": 1}          # option -> number of value words that follow it
HERDR_WORDS = {"herdr", "$HERDR_BIN", "${HERDR_BIN}"}


# Words the tokenizer refuses (fail closed, m7-cycle r10): each runs text it cannot see (`eval`, `alias`, `source`), and `.` the same
# for another file. `case` is modelled exactly at the top level (its `)` ends a command, `;;` ends one too) and refused inside
# `$(...)`, backticks and `<(...)`, where its pattern's `)` would be taken for the substitution's own.
UNMODELLED_WORDS = {"eval", "alias", "source"}
COMMAND_PREFIXES = {"if", "then", "elif", "else", "do", "while", "until", "!", "{", "time", "builtin", "command", "exec", "env",
                    "nice", "nohup"}
REDIRECTION = re.compile(r"&>>?|<<<|<<-?|<>|<&-?|<|>>|>&-?|>\||>")


def shell_commands(text):
    """(first line, words) of every simple command in a shell script, split the way bash splits it (m7-cycle r8): a
    backslash-newline vanishes without a space (`herdr pa\\`+`ne` is one word), a comment runs to its newline whatever it ends
    with, quotes are removed from the words (a quoted message is ONE word), `;` `&` `|` `(` `)` and newlines end a command, and
    the commands inside `$(...)`, backticks and `<(...)`/`>(...)` (also inside double quotes and `${...}`) are commands of their own.
    `$((...))` is opaque. Redirections (m7-cycle r9: `N>file`, `>file`, `>>file`, `2>&1`, `<file`, `<<<word`, `&>file`, a redirection
    operator followed by its target word) are not words of the command. A heredoc is refused (its body is not shell)."""
    cmds = []
    n = len(text)
    # frame: [kind, words, current word or None, line of the command's first word, the next word is a redirection target,
    #         depth of `(` still open, `case` statements still open]
    stack = [["top", [], None, 0, False, 0, 0]]
    line = 1
    i = 0

    def refuse(why):
        raise ValueError(f"line {line}: {why}: the checker does not model it exactly (m7-cycle r10); write it plainly")

    def end_word(f):
        if f[2] is not None:
            if f[4]:
                f[4] = False
            else:
                f[1].append(f[2])
                if f[2] in UNMODELLED_WORDS:
                    refuse(f"`{f[2]}`")
                if f[2] in ("case", "esac") and any(fr[0] in ("$(", "`") for fr in stack):
                    refuse(f"`{f[2]}` inside a command substitution (its `)` would close the substitution)")
            f[2] = None

    def end_cmd(f):
        end_word(f)
        if f[1]:
            k = 0
            while k < len(f[1]) and f[1][k] in COMMAND_PREFIXES:
                k += 1
            if f[1][k:k + 1] == ["."]:
                refuse("`.` (sourcing another file)")
            if f[1][k:k + 1] == ["case"]:
                f[6] += 1
            elif f[1][k:k + 1] == ["esac"]:
                f[6] -= 1
                if f[6] < 0:
                    refuse("`esac` without a `case`")
            cmds.append((f[3], f[1]))
        f[1] = []
        f[4] = False

    def add(f, ch):
        if f[2] is None:
            f[2] = ""
            if not f[1]:
                f[3] = line
        f[2] += ch

    def skip_arith(j):
        """j is just after `$((`; return the index after the matching `))`."""
        depth = 2
        while j < n and depth:
            depth += {"(": 1, ")": -1}.get(text[j], 0)
            j += 1
        return j

    def brace_param(j, f):
        """j is at the `${`; the whole expansion is one piece of the word (kept as written); `$(...)` inside it still runs."""
        nonlocal line
        start = j
        j += 2
        depth = 1
        while j < n and depth:
            c = text[j]
            if c == "\\":
                line += text.count("\n", j, j + 2)
                j += 2
            elif c == "'":
                k = text.find("'", j + 1)
                k = n if k < 0 else k
                line += text.count("\n", j, k)
                j = k + 1
            elif c == '"':
                j = double_quoted(j + 1, ["dq", [], None, line, False, 0, 0])
            elif text.startswith("$((", j):
                j = skip_arith(j + 3)
            elif text.startswith("$(", j) or c == "`":
                sub = ["`" if c == "`" else "$(", [], None, line, False, 0, 0]
                stack.append(sub)
                j = code(j + (1 if c == "`" else 2), sub)
            elif text.startswith("${", j):
                depth += 1
                j += 2
            else:
                if c == "}":
                    depth -= 1
                elif c == "\n":
                    line += 1
                j += 1
        add(f, text[start:j])
        return j

    def double_quoted(j, f):
        """j is just after the opening `"`; return the index after the closing one."""
        nonlocal line
        add(f, "")
        while j < n and text[j] != '"':
            c = text[j]
            if c == "\\" and j + 1 < n:
                if text[j + 1] == "\n":
                    line += 1
                elif text[j + 1] in '$"\\`':
                    add(f, text[j + 1])
                else:
                    add(f, c + text[j + 1])
                j += 2
            elif text.startswith("$((", j):
                add(f, "$((..))")
                j = skip_arith(j + 3)
            elif text.startswith("${", j):
                j = brace_param(j, f)
            elif text.startswith("$(", j) or c == "`":
                add(f, "$(..)")
                sub = ["`" if c == "`" else "$(", [], None, line, False, 0, 0]
                stack.append(sub)
                j = code(j + (1 if c == "`" else 2), sub)
            else:
                if c == "\n":
                    line += 1
                add(f, c)
                j += 1
        return j + 1

    def code(j, f):
        """Scan commands into frame f until its closer (`)` or a backtick) or the end of the text; return the next index."""
        nonlocal line
        while j < n:
            c = text[j]
            if c == "\\":
                if j + 1 < n and text[j + 1] == "\n":
                    line += 1
                elif j + 1 < n:
                    add(f, text[j + 1])
                j += 2
            elif c == "#" and f[2] is None:
                while j < n and text[j] != "\n":
                    j += 1
            elif c == "'":
                add(f, "")
                k = text.find("'", j + 1)
                k = n if k < 0 else k
                add(f, text[j + 1:k])
                line += text.count("\n", j, k)
                j = k + 1
            elif c == '"':
                j = double_quoted(j + 1, f)
            elif text.startswith("$((", j):
                add(f, "$((..))")
                j = skip_arith(j + 3)
            elif text.startswith("${", j):
                j = brace_param(j, f)
            elif c in "<>" and text.startswith("(", j + 1):
                add(f, "$(..)")                                  # process substitution
                sub = ["$(", [], None, line, False, 0, 0]
                stack.append(sub)
                j = code(j + 2, sub)
            elif c in "<>" or text.startswith("&>", j):
                if f[2] is not None and f[2].isdigit():
                    f[2] = None                                  # the file descriptor number of `2>file`
                else:
                    end_word(f)
                op = REDIRECTION.match(text, j)
                if op.group().startswith("<<") and not op.group().startswith("<<<"):
                    raise ValueError(f"line {line}: a heredoc: the checker does not read its body")
                if not op.group().endswith("-"):
                    f[4] = True
                j = op.end()
            elif text.startswith("$(", j) or c == "`":
                if c == "`" and f[0] == "`":
                    end_cmd(f)
                    stack.pop()
                    return j + 1
                add(f, "$(..)")
                sub = ["`" if c == "`" else "$(", [], None, line, False, 0, 0]
                stack.append(sub)
                j = code(j + (1 if c == "`" else 2), sub)
            elif c in " \t":
                end_word(f)
                j += 1
            elif c == "\n":
                end_cmd(f)
                line += 1
                j += 1
            elif c in ";&|(":
                end_cmd(f)
                if c == "(":
                    f[5] += 1
                j += 1
            elif c == ")":
                end_cmd(f)
                j += 1
                if f[5]:
                    f[5] -= 1                                    # closes a `(` of this frame (subshell, function, array, extglob)
                elif f[0] == "$(":
                    stack.pop()
                    return j
                elif f[0] != "top" or not f[6]:
                    refuse("a `)` that closes nothing")          # in the top frame only a case pattern's `)` is left
            else:
                add(f, c)
                j += 1
        end_cmd(f)
        return j

    code(0, stack[0])
    if stack[0][6]:
        refuse("a `case` without its `esac`")
    if len(stack) > 1:
        refuse("a substitution that never closes")
    return cmds


def herdr_call_problems(words):
    """Why each herdr call among a command's words is not a known read ([] when every one is): after the herdr word, the global
    options (HERDR_GLOBAL_OPTIONS, with their values) are skipped, then the next two words must be a noun and verb of
    HERDR_READS. A write, an unknown verb, an unknown option or a word that is not plainly a noun (`$verb`, `$(..)`) is a problem."""
    problems = []
    for k, w in enumerate(words):
        if w not in HERDR_WORDS:
            continue
        rest = words[k + 1:]
        i = 0
        while i < len(rest) and rest[i].startswith("-"):
            opt = rest[i].split("=", 1)[0]
            if opt not in HERDR_GLOBAL_OPTIONS:
                problems.append(f"unknown option {rest[i]!r}")
                break
            i += 1 if "=" in rest[i] else 1 + HERDR_GLOBAL_OPTIONS[opt]
        else:
            if tuple(rest[i:i + 2]) not in HERDR_READS:
                problems.append(f"{' '.join(rest[i:i + 2]) or 'nothing'!r} is not a known read")
    return problems


def guarded_function_lines(text):
    phys = text.splitlines()
    start = next(i for i, ln in enumerate(phys, 1) if ln.startswith("herdr_write() {"))
    end = next(i for i in range(start, len(phys) + 1) if phys[i - 1] == "}")
    return start, end


def unsafe_herdr_calls(text):
    """(line, words, problems) of every command outside herdr_write that runs herdr as anything but a known read. Comments, and
    log and die message texts (one quoted word), are not commands."""
    start, end = guarded_function_lines(text)
    return [(n, words, herdr_call_problems(words)) for n, words in shell_commands(text)
            if not start <= n <= end and herdr_call_problems(words)]


# The textual layer (m7-cycle r10): independent of the tokenizer. In the raw text with only backslash-newlines removed, every
# occurrence of the word `herdr` (or `HERDR_BIN`) outside herdr_write is followed by a known read (after `--session VALUE` and
# redirection words), or sits on a line of this exemption list: the exact text of a line (stripped) -> why it names herdr without
# running it. Comments and strings are NOT skipped: a new comment or message that names herdr in another way has to be rephrased
# ("Herdr" with a capital is not the word) or listed here with its reason.
_WRITE_FAILURE = "the failure text of a guarded write (tests assert it); it runs nothing"
TEXTUAL_EXEMPT = {
    '*) log "$4: herdr pane close $1 failed (exit $rc)"; return 3 ;;': _WRITE_FAILURE,
    'die "herdr pane close $old_pane_id (orphan $old_role)"': _WRITE_FAILURE,
    'log "WARN: ${tag}layout: herdr pane resize failed (exit $ec); leaving the layout as is"': _WRITE_FAILURE,
    '|| die "herdr tab create ($LANE5_TAB_LABEL)"': _WRITE_FAILURE,
    '[[ "$rc" -eq 0 ]] || die "herdr pane split ($label)"': _WRITE_FAILURE,
    '|| die "herdr agent start $1"': _WRITE_FAILURE,
    'clear_stale_reviewer_name || die "herdr agent rename $rv_pane --clear (stale ${rv_name} name)"': _WRITE_FAILURE,
    'die "herdr agent start ${rv_name}: $err"': _WRITE_FAILURE,
    '[[ "$rename_ok" == "1" ]] || die "herdr agent prompt "$rv_name" (/rename): $rename_err"': _WRITE_FAILURE,
    'log "herdr error (herdr agent prompt "$rv_name" (brief)): $err"': _WRITE_FAILURE,
    'die "herdr agent prompt "$rv_name" (brief): $err"': _WRITE_FAILURE,
    '|| die "herdr agent prompt "$CODER_NAME" (brief)"': _WRITE_FAILURE,
}
HERDR_WORD = re.compile(r"(?<!\w)herdr(?!\w)|HERDR_BIN")
_READ_ALTERNATIVES = "|".join(f"{noun}[ \\t]+{verb}" for noun, verb in sorted(HERDR_READS))
HERDR_READ_AFTER = re.compile(
    r"(?:[ \t]+(?:(?:\d*|&)(?:>>?|<|>&|<&)(?:\S+|[ \t]+\S+)"
    r"|--session(?:=\S+|[ \t]+(?:\"[^\"]*\"|'[^']*'|\S+))))*"
    rf"[ \t]+(?:{_READ_ALTERNATIVES})(?![\w-])")


def textual_herdr_problems(text):
    """(physical line, rest of the logical line) of every `herdr` / `HERDR_BIN` in the raw text (backslash-newlines removed,
    nothing inserted) outside herdr_write that is neither followed by a known read nor on a physical line of TEXTUAL_EXEMPT."""
    pieces = text.split("\\\n")
    joined = "".join(pieces)
    cuts = []                                     # joined offset of each removed backslash-newline
    for piece in pieces[:-1]:
        cuts.append((cuts[-1] if cuts else 0) + len(piece))
    start = joined.index("\nherdr_write() {") + 1
    end = joined.index("\n}\n", start) + 3
    problems = []
    for m in HERDR_WORD.finditer(joined):
        if start <= m.start() < end:
            continue
        at = m.start() + 2 * bisect.bisect_right(cuts, m.start())      # the same place in the original text
        line = text[text.rfind("\n", 0, at) + 1:(text.find("\n", at) if text.find("\n", at) >= 0 else len(text))].strip()
        if line in TEXTUAL_EXEMPT or HERDR_READ_AFTER.match(joined, m.end()):
            continue
        le = joined.find("\n", m.end())
        problems.append((line, joined[m.start():len(joined) if le < 0 else le]))
    return problems


def unguarded_pane_close_words(text):
    """(line, words) of every command outside herdr_write that has the words `pane close` in a row and is not a log or die call."""
    start, end = guarded_function_lines(text)
    return [(n, words) for n, words in shell_commands(text)
            if not start <= n <= end and words[0] not in ("log", "die")
            and any(words[k:k + 2] == ["pane", "close"] for k in range(len(words)))]


def test_no_herdr_write_call_exists_outside_the_guarded_function():
    """Over the script split into shell commands (shell_commands): every command outside herdr_write that has a herdr word is a
    known read (herdr_call_problems; unknown = refuse). Every other caller goes through herdr_write / safe_close / run_herdr
    herdr_write."""
    text = TEAM_SH.read_text()
    assert not unsafe_herdr_calls(text), unsafe_herdr_calls(text)
    lines = _script_lines()
    start = next(i for i, ln in enumerate(lines) if ln.startswith("herdr_write() {"))
    end = next(i for i in range(start, len(lines)) if lines[i] == "}")
    body = "\n".join(lines[start:end + 1])
    assert body.count("herdr pane close") == 1 and body.count("herdr agent prompt") == 1
    # and nothing builds a herdr command out of a variable that could hold a write verb outside it
    assert not [i + 1 for i, ln in enumerate(lines) if re.search(r"\$HERDR_BIN|\bcommand herdr\b|\bexec herdr\b", ln)]


UNGUARDED_WRITES = [
    "herdr pane close w9:p999",                                   # one line
    "herdr pane \\\n  close w9:p999",                              # continued after the noun
    "herdr \\\n  agent \\\n  prompt w9:p1 hello",                  # continued twice
    "x=1; herdr pane resize --pane w9:p1 --amount 0.1 \\\n  --direction left",
    "if true; then herdr agent rename w9:p1 x; fi",
    "herdr pa\\\nne close w9:p999",                                # a backslash-newline inside a word: bash removes it, no space
    "# a comment \\\nherdr agent prompt w9:p1 hello",              # a comment ends at its newline, the next line is a command
    "herdr 'pane' \"close\" w9:p999",                              # quotes around words
    "h\"erd\"r pane close w9:p999",                                # quotes inside the command word
    "x=$(herdr pane close w9:p999)",                               # command substitution
    "log \"x $(herdr pane close w9:p999)\"",                        # command substitution inside a message
    "x=`herdr agent prompt w9:p1 hello`",                          # backticks
    "(herdr pane split --pane w9:p1 --direction right)",           # subshell
    "herdr pane resize --pane w9:p1 --amount 0.1 --direction left | cat",
    "herdr --no-color pane close w9:p999",                         # an option before the noun
    "herdr --session example agent prompt w9:p1 hello",            # a global option with a value before the noun (m7-cycle r8 review)
    "herdr 2>/dev/null agent prompt w9:p1 hello",                  # a redirection before the noun (m7-cycle r8 review)
    "herdr --frobnicate agent list",                               # an unknown option, even before a read
    "herdr --session",                                             # a global option without its value, nothing after it
    "herdr agent frobnicate w9:p1",                                # an unknown verb
    "herdr frobnicate list",                                       # an unknown noun
    "herdr agent",                                                 # no verb
    "herdr agent prompt >/dev/null w9:p1 hello",                   # a redirection after the verb
    "herdr agent prompt w9:p1 hello 2>&1",
    "herdr agent prompt w9:p1 hello &>/dev/null",
    "herdr agent prompt w9:p1 hello >> out.log",
    ">/dev/null herdr agent prompt w9:p1 hello",                   # a redirection in front of the command word
    "2> err.log herdr --session x pane close w9:p999",             # a spaced redirection, then an option value
    "herdr pane \"$verb\" w9:p999",                                # the verb is not a plain word
    "herdr $noun close w9:p999",
    "herdr agent get w9:p1 && herdr agent prompt w9:p1 hello",     # a read does not excuse the next call
    "x=$(herdr agent get w9:p1 2>&1; herdr agent prompt w9:p1 hello)",
    "cat <(herdr agent prompt w9:p1 hello)",                       # process substitution
    "run_herdr herdr agent prompt w9:p1 hello",                    # wrapped
    "${HERDR_BIN} agent prompt w9:p1 hello",
    "log \"${x:-$(herdr agent prompt w9:p1 hello)}\"",             # a command substitution inside a parameter expansion
    'out="$(case "$op" in prompt) herdr agent prompt "$pane" "$text" ;; esac)"',   # the r9 review: the case pattern's `)`
    'out=`case "$op" in prompt) herdr agent prompt "$pane" "$text" ;; esac`',
    'h"erd"r agent prompt w9:p1 hello',                                # quotes inside the word
    "'herdr' agent prompt w9:p1 hello",
    'out="$( (true); herdr agent prompt w9:p1 hello )"',               # a subshell's `)` is not the substitution's
    'eval "herdr agent prompt w9:p1 hello"',
    'trap \'herdr agent prompt w9:p1 hello\' EXIT',                  # a string that runs later
    'bash -c "herdr agent prompt w9:p1 hello"',
    'case "$x" in a) herdr agent prompt w9:p1 hello ;; esac',          # a plain case at the top level is modelled exactly
]
UNGUARDED_WRITE_IDS = ["one-line", "continued", "continued-twice", "after-semicolon", "inline-if", "split-word", "comment-backslash", "quoted-words",
        "quoted-command", "substitution", "substitution-in-message", "backticks", "subshell", "piped", "option-first",
        "session-option", "redirect-first", "unknown-option", "option-without-value", "unknown-verb", "unknown-noun", "no-verb",
        "redirect-after-verb", "redirect-dup", "redirect-both", "redirect-append", "redirect-before-command", "spaced-redirect",
        "dynamic-verb", "dynamic-noun", "read-then-write", "write-after-read-in-substitution", "process-substitution", "wrapped",
        "bin-variable", "parameter-expansion", "case-in-substitution", "case-in-backticks", "quotes-in-word", "quoted-word", "subshell-in-substitution",
        "eval-string", "trap-string", "bash-c", "top-level-case"]
# Each layer is tested alone. The textual layer reads the raw text, so a word split by quotes is not `herdr` to it; the tokenizer
# sees a quoted string as one word, so text that runs later (`trap '...'`, `bash -c "..."`) is not a herdr call to it. Between them
# every spelling above is caught.
TEXTUAL_BLIND = {"quoted-command", "quotes-in-word"}
TOKENIZER_BLIND = {"trap-string", "bash-c"}


def tokenizer_layer_rejects(text):
    """Whether the first layer (shell_commands + herdr_call_problems) refuses the script: a call that is not a known read, or a
    construct the tokenizer does not model (ValueError)."""
    try:
        return bool(unsafe_herdr_calls(text))
    except ValueError:
        return True


@pytest.mark.parametrize("added", UNGUARDED_WRITES, ids=UNGUARDED_WRITE_IDS)
def test_the_structural_test_rejects_an_unguarded_write_in_any_spelling(added, request):
    """The tokenizer layer alone."""
    if request.node.callspec.id in TOKENIZER_BLIND:
        pytest.skip("not a herdr word for the tokenizer: the textual layer's case")
    text = TEAM_SH.read_text()
    assert not tokenizer_layer_rejects(text)
    assert tokenizer_layer_rejects(text + "\n" + added + "\n"), f"{added!r} was not recognized as an unguarded write"


@pytest.mark.parametrize("added", UNGUARDED_WRITES, ids=UNGUARDED_WRITE_IDS)
def test_the_textual_layer_rejects_an_unguarded_write_in_any_spelling(added, request):
    """The textual layer alone (it never runs the tokenizer)."""
    if request.node.callspec.id in TEXTUAL_BLIND:
        pytest.skip("not the word herdr in the raw text: the tokenizer layer's case")
    text = TEAM_SH.read_text()
    assert textual_herdr_problems(text) == []
    assert textual_herdr_problems(text + "\n" + added + "\n"), f"{added!r} was not recognized by the textual layer"


@pytest.mark.parametrize("added", [
    "herdr pane get w9:p1",
    "herdr agent get w9:p1 2>/dev/null",
    "herdr 2>/dev/null agent list",                                # the reviewer's redirection, with a read
    "herdr --session example agent list",                          # the reviewer's option, with a read
    "herdr --session=example pane layout --pane w9:p1 2>&1",
    "x=$(herdr pane list 2>/dev/null | cat)",
    "out=\"$(herdr agent get \"$1\" 2>&1)\" || ec=$?",
    "run_herdr herdr agent list",
    "herdr agent list >\"$tmp\" 2>&1 </dev/null",
    "herdr agent list &>/dev/null",
    "herdr agent get w9:p1 | jq -r .result",
    "while read -r p; do herdr pane get \"$p\"; done < <(herdr pane list)",
], ids=["pane-get", "redirect-after", "redirect-before", "session-before", "session-equals", "pipe", "assigned", "wrapped",
        "redirects", "both-redirect", "piped", "process-substitution"])
def test_the_structural_test_accepts_a_known_read_in_any_spelling(added):
    text = TEAM_SH.read_text() + "\n" + added + "\n"
    assert unsafe_herdr_calls(text) == []
    assert textual_herdr_problems(text) == []


def test_every_allowed_herdr_read_is_used_by_the_script():
    text = TEAM_SH.read_text()
    used = {tuple(words[k + 1:k + 3]) for _, words in shell_commands(text) for k, w in enumerate(words) if w in HERDR_WORDS}
    assert HERDR_READS <= used, sorted(HERDR_READS - used)


def test_the_structural_test_refuses_a_heredoc_it_cannot_read():
    with pytest.raises(ValueError, match="heredoc"):
        shell_commands("cat <<EOF\nherdr pane close x\nEOF\n")


def test_the_structural_test_ignores_comments_and_message_texts_but_not_a_continued_write_after_them():
    text = TEAM_SH.read_text()
    assert unsafe_herdr_calls(text + '\n# herdr pane close w9:p999\nlog "herdr pane close w9:p999"\n') == []
    assert unsafe_herdr_calls(text + '\nlog "x" \\\n  && herdr pane close w9:p999\n')


@pytest.mark.parametrize("added", [
    'die "herdr pane close w9:p999 \\\n  failed"',                  # a message continued over a line
    'log "herdr agent prompt w9:p1 hello\nherdr pane close w9:p999"',  # a message that spans lines
    "log 'herdr pane close w9:p999' # herdr agent rename w9:p1 x",
    "echo herdr\\ pane\\ close",                                    # one escaped word, not three
    "x=$((1 + 2)) # herdr pane close w9:p999",
], ids=["continued-message", "multi-line-message", "single-quoted", "escaped-spaces", "arithmetic"])
def test_the_structural_test_does_not_flag_text_that_bash_never_runs(added):
    text = TEAM_SH.read_text()
    assert unsafe_herdr_calls(text + "\n" + added + "\n") == []


# --- m7-cycle r10: the tokenizer fails closed; the textual layer does not depend on it ---

@pytest.mark.parametrize("script", [
    'out="$(case "$op" in prompt) herdr agent prompt "$pane" "$text" ;; esac)"',   # the r9 review
    'out="$(case x in a) true ;; esac)"',
    'x=`case x in a) true ;; esac`',
    'cat <(case x in a) true ;; esac)',
    'x="$(echo "$(case x in a) true ;; esac)")"',
    'x="$(echo case)"',                                  # even as an argument: fail closed
    'eval "$cmd"',
    'x=1 eval "$cmd"',
    'if true; then eval "$cmd"; fi',
    'alias herdr=true',
    'source ./other.sh',
    '. ./other.sh',
    'builtin . ./other.sh',
    'if true; then . ./other.sh; fi',
    'echo a)',                                           # a `)` that closes nothing
    'case x in a) true ;;',                              # a case that never ends
    'esac',                                              # an esac without a case
    'x=$(echo a',                                        # a substitution that never closes
], ids=["reviewer-case", "case-in-substitution", "case-in-backticks", "case-in-process-substitution", "nested-case", "case-word",
        "eval", "eval-after-assignment", "eval-after-then", "alias", "source", "dot", "builtin-dot", "dot-after-then",
        "stray-paren", "case-without-esac", "esac-without-case", "open-substitution"])
def test_the_tokenizer_refuses_what_it_does_not_model(script):
    with pytest.raises(ValueError, match=r"line \d+: .*the checker does not model it exactly"):
        shell_commands(script + "\n")


def test_the_tokenizer_models_a_top_level_case_exactly():
    cmds = shell_commands('case "$1" in\n  a|b) herdr agent list ;;\n  *) log "x" ;; esac\nx=$(printf y | wc)\nf() { true; }\narr=(a b)\n')
    assert cmds == [(1, ["case", "$1", "in"]), (2, ["a"]), (2, ["b"]), (2, ["herdr", "agent", "list"]), (3, ["*"]),
                    (3, ["log", "x"]), (3, ["esac"]), (4, ["printf", "y"]), (4, ["wc"]), (4, ["x=$(..)"]), (5, ["f"]),
                    (5, ["{", "true"]), (5, ["}"]), (6, ["arr="]), (6, ["a", "b"])]


def test_a_parenthesis_inside_a_substitution_pairs_with_its_own_opener():
    cmds = shell_commands('x="$( (true); herdr agent prompt a b )" ; echo done\n')
    assert cmds == [(1, ["true"]), (1, ["herdr", "agent", "prompt", "a", "b"]), (1, ["x=$(..)"]), (1, ["echo", "done"])]


def test_the_real_script_passes_both_layers():
    text = TEAM_SH.read_text()
    assert unsafe_herdr_calls(text) == [] and textual_herdr_problems(text) == []


def test_the_textual_layer_flags_a_comment_or_message_that_names_herdr_unless_it_is_exempt():
    text = TEAM_SH.read_text()
    assert textual_herdr_problems(text + "\n# herdr pane close w9:p999\n")                       # comments are not skipped
    assert textual_herdr_problems(text + '\nlog "herdr pane close w9:p999"\n')                    # nor strings
    assert textual_herdr_problems(text + '\nlog "x" \\\n  && herdr pane close w9:p999\n')
    assert textual_herdr_problems(text + "\n# Herdr pane close w9:p999\n") == []               # "Herdr" is not the word
    assert unsafe_herdr_calls(text + '\nlog "herdr pane close w9:p999"\n') == []                  # the tokenizer layer alone ignores messages


def test_every_exemption_of_the_textual_layer_is_still_needed_and_has_a_reason():
    text = TEAM_SH.read_text()
    lines = {ln.strip() for ln in text.splitlines()}
    stale = [ln for ln in TEXTUAL_EXEMPT if ln not in lines]
    assert not stale, f"exempt lines that team.sh no longer has: {stale}"
    assert all(why.strip() for why in TEXTUAL_EXEMPT.values())
    # without the list, exactly the exempt lines are flagged: nothing in it is dead weight
    flagged = {line for line, _ in _textual_problems_without_exemptions(text)}
    assert flagged == set(TEXTUAL_EXEMPT)
    assert len(TEXTUAL_EXEMPT) <= 12


def _textual_problems_without_exemptions(text):
    saved = dict(TEXTUAL_EXEMPT)
    TEXTUAL_EXEMPT.clear()
    try:
        return textual_herdr_problems(text)
    finally:
        TEXTUAL_EXEMPT.update(saved)


def test_the_tokenizer_splits_words_the_way_bash_does():
    cmds = shell_commands('herdr pa\\\nne close "a b" \'c d\' e\\ f # note \\\nnext one; x=$(cat y | wc) z\n')
    assert cmds == [(1, ["herdr", "pane", "close", "a b", "c d", "e f"]), (3, ["next", "one"]), (3, ["cat", "y"]), (3, ["wc"]),
                    (3, ["x=$(..)", "z"])]


def test_the_tokenizer_removes_redirections_from_the_words():
    cmds = shell_commands('herdr 2>/dev/null agent >"$f" list 2>&1 &>o >>a.log <in <<<"$x" 3>&- >&2 1>& 2 b\n'
                          'echo ${x:-<none>} ${y//>/ } "${z:-<unset>}" >/dev/null\n'
                          'cat <(herdr pane list) >(wc) a2>b\n')
    assert cmds == [(1, ["herdr", "agent", "list", "b"]), (2, ["echo", "${x:-<none>}", "${y//>/ }", "${z:-<unset>}"]),
                    (3, ["herdr", "pane", "list"]), (3, ["wc"]), (3, ["cat", "$(..)", "$(..)", "a2"])]


def test_every_pane_close_goes_through_safe_close_and_the_guard():
    text = TEAM_SH.read_text()
    assert "herdr pane close" in text
    # `pane close` as words is the guard's dispatch (and log/die texts, which are one quoted word): no other command has it
    assert not unguarded_pane_close_words(text), unguarded_pane_close_words(text)
    start, end = guarded_function_lines(text)
    inside = [words for n, words in shell_commands(text) if start <= n <= end and words[:3] == ["herdr", "pane", "close"]]
    assert inside == [["herdr", "pane", "close", "$pane"]]


@pytest.mark.parametrize("added", [
    "herdr pa\\\nne close w9:p999",
    "# a comment \\\nherdr pane close w9:p999",
    "safe=1; herdr pane \\\n close w9:p999",
    "run_herdr herdr pane close w9:p999",
], ids=["split-word", "comment-backslash", "continued", "wrapped"])
def test_the_pane_close_test_rejects_a_close_spelled_around_the_line_end(added):
    text = TEAM_SH.read_text()
    assert unguarded_pane_close_words(text) == []
    assert unguarded_pane_close_words(text + "\n" + added + "\n")


# finding 1: the terminal is checked by the last read before the close, whatever read comes before it

@pytest.mark.parametrize("path", ["name", "orphan", "trap"])
def test_a_terminal_replaced_between_the_reads_and_the_close_is_not_closed(tmp_path, path):
    if path == "name":
        proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], flip_on_agent_get={"w9:p999": "term_reused"})
        assert proc.returncode != 0 and not splits_of(st)
        pane = "w9:p999"
    elif path == "orphan":
        proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], flip_on_agent_get={"w9:p999": "term_reused"})
        assert proc.returncode == 0, proc.stderr
        pane = "w9:p999"
    else:
        proc, st = run_team(tmp_path, brief_failures=[{"code": "agent_prompt_timeout"}], flip_on_agent_get={"w9:p12": "term_reused"})
        assert proc.returncode != 0 and "cleanup: run failed" in proc.stderr
        pane = "w9:p12"
        assert "w9:p11" in closes(st)  # the pane that is still ours is cleaned up
    assert pane not in closes(st) and "no longer matches" in proc.stderr
    assert pane in st["panes"]


@pytest.mark.parametrize("fields", [{"terminal_id": "term_other"}, {"terminal_id": 7}, {"terminal_id": ""}, {"terminal_id": None}],
                         ids=["other", "number", "empty", "null"])
def test_an_agent_record_that_names_another_or_an_unusable_terminal_is_not_closed(tmp_path, fields):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], agent_fields={"w9:p999": fields})
    assert proc.returncode != 0 and "w9:p999" not in closes(st) and not splits_of(st)


# finding 3: name-based cleanup needs the current registration to be the worker we discovered

def test_a_name_registered_to_another_agent_at_the_fresh_read_is_not_closed(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-coder", "w9:p999")], name_on_get={"w9:p999": "bystander"})
    assert proc.returncode != 0
    assert "w9:p999" not in closes(st) and "w9:p999" in st["panes"] and not splits_of(st)
    assert "hosts 'bystander'" in proc.stderr


def test_an_orphan_pane_that_now_hosts_another_agent_is_kept_with_its_record(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], extra_agents=[("bystander", "w9:p999")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st)
    assert "mml-coder w9:p999 term_999\n" in (tmp_path / "cache" / "mml-team.panes").read_text()


# finding 4: team prompts go to the recorded pane, after a check of what is registered there

def test_prompts_starts_and_renames_are_addressed_by_pane_id_never_by_name(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", coder3="ok", coder4="ok", reviewer2=True, reviewer3=True,
                        start_failures=[STALE], clear_failures=[CLEAR_GONE])
    assert proc.returncode == 0, proc.stderr
    for call in st["raw_calls"]:
        if call[:2] in (["agent", "prompt"], ["agent", "rename"]):
            assert re.fullmatch(r"w9:p\d+", call[2]), call
        if call[:2] == ["agent", "start"]:
            assert re.fullmatch(r"w9:p\d+", opt(call, "--pane"))
    assert any(c[:2] == ["agent", "rename"] and "--clear" in c for c in st["raw_calls"])
    briefs = [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]]
    assert len(briefs) == 7  # coder, coder2, coder3, coder4, reviewer, reviewer2, reviewer3


def test_a_name_rebound_to_another_pane_before_the_first_reviewer_prompt_delivers_nothing_there(tmp_path):
    # review r5 finding 4: the prompts were sent to "mml-reviewer", whoever held that name by then
    proc, st = run_team(tmp_path, rebind_name_on_prompt="mml-reviewer")
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and c[2] == "w9:p999"]
    assert [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and c[2] == "w9:p12" and "Reviewer brief" in c[3]]


@pytest.mark.parametrize("pane,step", [("w9:p12", "reviewer"), ("w9:p11", "coder")])
def test_a_pane_whose_agent_is_registered_under_another_name_gets_no_prompt(tmp_path, pane, step):
    proc, st = run_team(tmp_path, name_on_get={pane: "bystander"})
    assert proc.returncode != 0
    assert not [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and c[2] == pane]
    assert "hosts 'bystander'" in proc.stderr


def test_coder2_is_not_briefed_when_its_pane_hosts_another_agent_and_the_run_carries_on(tmp_path):
    proc, st = run_team(tmp_path, coder2="ok", name_on_get={"w9:p12": "bystander"})
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and c[2] == "w9:p12"]
    assert "WARN: could not brief mml-coder2" in proc.stderr


def test_a_reviewer_pane_whose_terminal_was_replaced_before_a_prompt_gets_none(tmp_path):
    proc, st = run_team(tmp_path, flip_on_agent_get={"w9:p12": "term_reused"})
    assert proc.returncode != 0
    assert not [c for c in st["raw_calls"] if c[:2] == ["agent", "prompt"] and c[2] == "w9:p12"]


# finding 5: the final orchestrator rename needs a usable, unprotected, same-terminal identity

def renames_of_own_pane(st):
    return [c for c in st["raw_calls"] if c[:3] == ["agent", "rename", "w9:p1"]]


def test_a_lost_name_is_reapplied_once_on_the_same_terminal(tmp_path):
    proc, st = run_team(tmp_path, after_brief={"agent_fields": {"w9:p1": {"name": "claude"}}})
    assert proc.returncode == 0, proc.stderr
    assert len(renames_of_own_pane(st)) == 2


@pytest.mark.parametrize("mode", ["name_number", "invalid_json", "agent_null", "no_result", "fail_other"])
def test_an_unusable_final_lookup_is_warned_about_and_the_registration_left_alone(tmp_path, mode):
    proc, st = run_team(tmp_path, after_brief={"agent_get_modes": {"w9:p1": mode}})
    assert proc.returncode == 0, proc.stderr
    assert len(renames_of_own_pane(st)) == 1  # step 1's only
    assert "leaving the registration alone" in proc.stderr and "re-applying anyway" not in proc.stderr


@pytest.mark.parametrize("name", ["mml-automater", "mml-coder", "mml-coder2", "mml-reviewer", "mml-reviewer3"])
def test_a_protected_name_at_the_final_lookup_is_never_renamed(tmp_path, name):
    proc, st = run_team(tmp_path, after_brief={"agent_fields": {"w9:p1": {"name": name}}})
    assert proc.returncode == 0, proc.stderr
    assert len(renames_of_own_pane(st)) == 1
    assert "not renaming it" in proc.stderr


@pytest.mark.parametrize("title", ["MML Automater", "MML Coder 2", "MML Reviewer 3", "MML Coder2"])
def test_a_protected_title_at_the_final_lookup_is_never_renamed(tmp_path, title):
    proc, st = run_team(tmp_path, after_brief={"agent_fields": {"w9:p1": {"name": "claude", "terminal_title_stripped": title}}})
    assert proc.returncode == 0, proc.stderr
    assert len(renames_of_own_pane(st)) == 1 and "not renaming it" in proc.stderr


def test_our_own_terminal_changed_by_the_final_rename_is_not_renamed(tmp_path):
    proc, st = run_team(tmp_path, after_brief={"agent_fields": {"w9:p1": {"name": "claude"}}, "pane_fields": {"w9:p1": {"terminal_id": "term_new"}}})
    assert proc.returncode == 0, proc.stderr
    assert len(renames_of_own_pane(st)) == 1
    assert "no longer matches" in proc.stderr and "could not re-apply orchestrator name" in proc.stderr


# finding 6: a record survives an unknown lookup; only a confirmed disappearance or replacement drops it

def state_records(tmp_path):
    return (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()


@pytest.mark.parametrize("kw", [
    {"pane_get_fails": ["w9:p999"]},
    {"agent_get_modes": {"w9:p999": "fail_other"}},
    {"agent_get_modes": {"w9:p999": "invalid_json"}},
    {"pane_fields": {"w9:p999": {"terminal_title_stripped": 7}}},
], ids=["pane-get-fails", "agent-get-fails", "agent-get-invalid", "title-unusable"])
def test_an_orphan_record_survives_an_unknown_lookup_and_is_cleaned_up_once_it_recovers(tmp_path, kw):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], **kw)
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "w9:p999" in st["panes"]
    assert "mml-coder w9:p999 term_999" in state_records(tmp_path)
    first_calls = len(st["calls"])

    def recover(state):
        state["pane_get_fails"], state["agent_get_modes"], state["pane_fields"] = [], {}, {}

    proc2, st2 = run_again(tmp_path, recover)
    assert proc2.returncode == 0, proc2.stderr
    assert "w9:p999" in [c[2] for c in st2["calls"][first_calls:] if c[:2] == ["pane", "close"]]
    assert "w9:p999" not in st2["panes"]
    assert "mml-coder w9:p999 term_999" not in state_records(tmp_path)


def test_an_orphan_record_for_a_pane_that_is_gone_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p77", "term_77")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p77" not in " ".join(state_records(tmp_path))


def test_an_orphan_record_whose_pane_now_has_another_terminal_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_old")])
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and "w9:p999" not in " ".join(state_records(tmp_path))


def test_an_orphan_record_for_a_pane_that_was_closed_is_dropped(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")])
    assert proc.returncode == 0, proc.stderr  # control: closed and dropped
    assert "w9:p999" in closes(st) and "w9:p999" not in " ".join(state_records(tmp_path))


# finding 8: the layout is parsed strictly before it is used as ownership evidence

def rect(**kw):
    return dict({"x": 0, "y": 0, "width": 10, "height": 10}, **kw)


BAD_LAYOUTS = {
    "outsider-x-null": {"panes": {"w9:p60": {"rect": rect(x=None)}}},
    "outsider-rect-missing": {"panes": {"w9:p60": {"rect": "DELETE"}}},
    "outsider-rect-null": {"panes": {"w9:p60": {"rect": None}}},
    "outsider-width-string": {"panes": {"w9:p60": {"rect": rect(width="10")}}},
    "outsider-width-zero": {"panes": {"w9:p60": {"rect": rect(width=0)}}},
    "outsider-height-negative": {"panes": {"w9:p60": {"rect": rect(height=-5)}}},
    "outsider-y-bool": {"panes": {"w9:p60": {"rect": rect(y=True)}}},
    "pane-id-number": {"panes": {"w9:p60": {"pane_id": 7}}},
    "pane-id-missing": {"panes": {"w9:p60": {"pane_id": "DELETE"}}},
    "duplicate-pane": {"extra_panes": [{"pane_id": "w9:p60", "rect": rect()}]},
    "our-pane-dropped": {"drop_panes": ["w9:p1"]},
    "split-ratio-string": {"splits": {"split_0": {"ratio": "0.5"}}},
    "split-ratio-high": {"splits": {"split_0": {"ratio": 1.5}}},
    "split-ratio-zero": {"splits": {"split_0": {"ratio": 0}}},
    "split-direction": {"splits": {"split_0": {"direction": "sideways"}}},
    "split-id-empty": {"splits": {"split_0": {"id": ""}}},
    "split-id-missing": {"splits": {"split_0": {"id": "DELETE"}}},
    "split-rect-null": {"splits": {"split_0": {"rect": None}}},
    "split-rect-x-string": {"splits": {"split_0": {"rect": rect(x="0")}}},
    "splits-object": {"top": {"splits": {}}},
    "splits-null": {"top": {"splits": None}},
    "panes-null": {"top": {"panes": None}},
    "panes-empty": {"top": {"panes": []}},
    "raw-not-json": {"raw": "not json"},
    "raw-no-layout": {"raw": '{"result":{}}'},
    "raw-layout-array": {"raw": '{"result":{"layout":[]}}'},
}


def test_the_reproduction_of_finding_8_changes_nothing(tmp_path):
    # the user's split at ratio 0.7 holds the unrelated pane w9:p60 whose reported x is null: it used to be read as "ours"
    proc, st = run_team(tmp_path, third_pane=True, third_ratio=0.7, layout_edit=BAD_LAYOUTS["outsider-x-null"])
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st) and st["tabs"]["w9:t1"]["r"] == 0.7
    assert "WARN: could not read a usable pane layout" in proc.stderr


def test_a_well_formed_layout_with_the_users_split_still_leaves_it_alone(tmp_path):
    proc, st = run_team(tmp_path, third_pane=True, third_ratio=0.7)
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st) and st["tabs"]["w9:t1"]["r"] == 0.7


@pytest.mark.parametrize("name", sorted(BAD_LAYOUTS))
def test_an_unusable_layout_only_warns_and_resizes_nothing(tmp_path, name):
    # ratio_override makes the coder's split off its expected ratio, so a layout that was believed would be corrected
    proc, st = run_team(tmp_path, third_pane=True, third_ratio=0.7, ratio_override={0: 0.25}, layout_edit=BAD_LAYOUTS[name])
    assert proc.returncode == 0, proc.stderr
    assert not resizes(st), [c for c in st["calls"] if c[:2] == ["pane", "resize"]]
    assert "WARN: could not read a usable pane layout" in proc.stderr


# ---- m7-cycle r7: members of a resized split, contradicting reads, continued shell commands ---------------------------
# (the structural test for continued commands is above, next to the r6 one)

def resize_calls(st):
    return [c for _, c in raw_writes(st) if c[:2] == ["pane", "resize"]]


MEMBER_CHANGES = {
    "replaced-and-registered": {"panes": {"w9:p12": "term_replacement"}, "agents": [{"name": "bystander", "pane_id": "w9:p12", "terminal_id": "term_replacement"}]},
    "replaced-only": {"panes": {"w9:p12": "term_replacement"}},
    "same-terminal-new-agent": {"agents": [{"name": "bystander", "pane_id": "w9:p12", "terminal_id": "term_12"}]},
    "worker-name-on-it": {"agents": [{"name": "mml-coder", "pane_id": "w9:p12", "terminal_id": "term_12"}]},
}


@pytest.mark.parametrize("change", MEMBER_CHANGES)
def test_a_split_with_a_replaced_or_unknown_non_origin_member_is_not_resized(tmp_path, change):
    # review r6 finding 2: ratio_override {0: 0.7} makes the root split (origin w9:p1) off; the coder's w9:p11 and the
    # reviewer's w9:p12 are its other members. w9:p12 is replaced just before the first layout answer.
    proc, st = run_team(tmp_path, ratio_override={0: 0.7}, on_layout=MEMBER_CHANGES[change])
    assert not resize_calls(st), (resize_calls(st), proc.stderr)
    assert "member pane w9:p12 could not be proven ours" in proc.stderr


def test_a_split_whose_members_are_all_ours_is_still_resized(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.7})
    assert proc.returncode == 0, proc.stderr
    (resize,) = resize_calls(st)
    assert opt(resize, "--pane") == "w9:p1" and "member pane" not in proc.stderr


def test_the_members_of_a_split_are_read_before_its_resize_and_the_resize_is_still_guarded(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={0: 0.7})
    assert proc.returncode == 0, proc.stderr
    i = next(i for i, c in enumerate(st["raw_calls"]) if c[:2] == ["pane", "resize"])
    before = st["raw_calls"][:i]
    for member in ("w9:p11", "w9:p12"):
        assert ["agent", "get", member] in before[-12:] and ["pane", "get", member] in before[-12:], member
    assert_every_write_follows_a_read_of_its_pane(st)


def test_a_member_replaced_in_a_lower_split_leaves_that_split_alone_but_not_a_healthy_one(tmp_path):
    # the coder-over-reviewer split (origin w9:p11) holds w9:p11 and w9:p12 only; the root one also holds w9:p1
    proc, st = run_team(tmp_path, ratio_override={1: 0.7}, on_layout=MEMBER_CHANGES["replaced-and-registered"])
    assert not resize_calls(st), proc.stderr
    assert "member pane w9:p12 could not be proven ours" in proc.stderr


# finding 3: an agent answer and a pane answer that disagree on the terminal are unknown, not a replacement
def test_an_agent_and_a_pane_answer_that_disagree_on_the_terminal_keep_the_record(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")],
                        agent_fields={"w9:p999": {"terminal_id": "term_other"}}, bystander_title="whatever")
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" in st["panes"] and not [c for _, c in raw_writes(st) if c[:3] == ["pane", "close", "w9:p999"]]
    assert "the reads contradict each other" in proc.stderr
    assert "mml-coder w9:p999 term_999" in (tmp_path / "cache" / "mml-team.panes").read_text()  # the record is kept


def test_the_record_kept_for_contradicting_reads_is_cleaned_up_once_they_agree(tmp_path):
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], bystander_title="whatever",
                        agent_fields={"w9:p999": {"terminal_id": "term_other"}})
    assert "w9:p999" in st["panes"]
    kept = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-coder w9:p999 term_999" in kept

    def agree(s):
        s["agent_fields"] = {}
        s["agents"] = [a for a in s["agents"] if a["pane_id"] != "w9:p999"]  # a bare shell again

    proc2, st2 = run_again(tmp_path, agree)
    assert proc2.returncode == 0, proc2.stderr
    assert "w9:p999" not in st2["panes"]
    assert "mml-coder w9:p999 term_999" not in (tmp_path / "cache" / "mml-team.panes").read_text()


def test_a_pane_that_says_another_terminal_twice_is_a_replacement_and_drops_the_record(tmp_path):
    # the agent answer is older than the pane's replacement (flip right after the agent read): both pane reads agree, so replaced
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], bystander_title="whatever",
                        flip_on_agent_get={"w9:p999": "term_flipped"})
    assert "w9:p999" in st["panes"] and st["panes"]["w9:p999"] == "term_flipped"
    assert "mml-coder w9:p999" not in (tmp_path / "cache" / "mml-team.panes").read_text()


# ---- lane 5: the "MML Lane 5" tab (m7-teamlane5): mml-coder5 (worktree $HOME/MML1-swfix on swfix) on the left at full height,
# mml-reviewer4 over mml-reviewer5 on the right, in a second tab of the orchestrator's workspace. The scenarios run the real
# script against the stub only (never a real herdr): tabs, a pane per new tab, `tab list` / `tab create`.

LANE5 = dict(coder5="ok", reviewer4=True, reviewer5=True)
HAND_MADE = ("mml-coder5", "mml-reviewer4", "mml-reviewer5")   # the panes of the hand-built tab: no state record, only agent names
L5_TAB = "w9:t101"                                              # the stub's first tab created by `tab create`
# with the coder and the reviewer in the main grid (p11, p12) the lane-5 panes follow: the tab's root pane p13, then p14 and p15
L5_FULL = ("right", 0.5, "w9:p13", ("down", 0.5, "w9:p14", "w9:p15"))
MAIN_ONLY, _ = lane_layout(LEFT)


def warns(proc):
    """The WARN lines of a run, except the missing worktrees of the other coders (the cases do not make them)."""
    return [ln for ln in proc.stderr.splitlines() if "WARN" in ln and "worktree" not in ln]


def tab_creates(st):
    return [c for c in st["calls"] if c[:2] == ["tab", "create"]]


def lane5_tabs(st):
    return {t: n for t, n in st["tab_labels"].items() if n == "MML Lane 5"}


def agent_pane(st, name):
    return next((a["pane_id"] for a in st["agents"] if a["name"] == name), None)


def test_lane5_fresh_build_makes_the_tab_the_three_panes_and_the_layout(tmp_path):
    proc, st = run_team(tmp_path, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert not warns(proc)
    # the tab: one, labelled, in our workspace, made through our own pane; the root pane is coder5's (no stray shell)
    (create,) = tab_creates(st)
    assert create[2:] == ["--workspace", "w9", "--label", "MML Lane 5", "--cwd", str(tmp_path / "MML1-swfix"), "--env", "MML_ROLE=coder", "--no-focus"]
    assert set(st["tabs"]) == {"w9:t1", L5_TAB} and lane5_tabs(st) == {L5_TAB: "MML Lane 5"}
    assert tab_shape(st, L5_TAB) == L5_FULL
    # the main tab is exactly what it was without lane 5
    assert tab_shape(st) == MAIN_ONLY
    # the two splits: reviewer4 right of coder5, reviewer5 under reviewer4, both in our directory, as reviewers
    r4, r5 = splits_of(st)[2:]
    assert (opt(r4, "--pane"), opt(r4, "--direction"), opt(r4, "--ratio")) == ("w9:p13", "right", "0.5")
    assert (opt(r5, "--pane"), opt(r5, "--direction"), opt(r5, "--ratio")) == ("w9:p14", "down", "0.5")
    assert opt(r4, "--cwd") == opt(r5, "--cwd") == str(tmp_path / "main") and opt(r4, "--env") == opt(r5, "--env") == "MML_ROLE=reviewer"
    assert not resizes(st)
    # names, titles, flags and briefs
    assert [agent_pane(st, n) for n in HAND_MADE] == ["w9:p13", "w9:p14", "w9:p15"]
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder5"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p13"
    assert start[start.index("--") + 1:] == ["--model", "claude-opus-5-5", "--effort", "high", "-n", "MML Coder 5", "--remote-control", "MML Coder 5"]
    briefs = {c[2]: c[3] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]}
    assert "'Coder brief' and 'Coder 5 brief'" in briefs["mml-coder5"] and str(tmp_path / "main" / "docs" / "team.md") in briefs["mml-coder5"]
    for name in ("mml-reviewer4", "mml-reviewer5"):
        assert briefs[name] == briefs["mml-reviewer"] and "'Reviewer brief'" in briefs[name]
        (rev_start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", name]]
        assert opt(rev_start, "--kind") == "codex"
    titles = {a["name"]: a.get("terminal_title_stripped") for a in st["agents"]}
    assert titles["mml-reviewer4"] == "MML Reviewer 4 | MML1" and titles["mml-reviewer5"] == "MML Reviewer 5 | MML1"
    # the state file, the log
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-reviewer", "mml-coder5", "mml-reviewer4", "mml-reviewer5"]
    assert "mml-coder5 will work in" in proc.stderr
    assert "coder5=w9:p13 reviewer4=w9:p14 reviewer5=w9:p15" in proc.stderr.splitlines()[-1]
    assert_every_write_follows_a_read_of_its_pane(st)


def test_the_final_log_line_names_none_for_the_lane5_members_that_are_off(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    assert "coder5=<none> reviewer4=<none> reviewer5=<none>" in proc.stderr.splitlines()[-1]
    assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1"}


def test_lane5_geometry_is_a_left_half_and_a_right_column_of_two_halves(tmp_path):
    proc, st = run_team(tmp_path, **LANE5)
    assert proc.returncode == 0, proc.stderr
    panes = rects(st["tabs"][L5_TAB], (0, 0, 187, 60))
    assert panes["w9:p13"][3] == 60 and panes["w9:p13"][2] in (93, 94)                  # coder5: full height, half the width
    assert panes["w9:p14"][2] == panes["w9:p15"][2] == 187 - panes["w9:p13"][2]                # the right column: the other half
    assert abs(panes["w9:p14"][3] - panes["w9:p15"][3]) <= 1 and panes["w9:p14"][3] + panes["w9:p15"][3] == 60


def test_lane5_rerun_with_the_hand_made_panes_closes_them_and_leaves_one_tab(tmp_path):
    # today's tab: made by hand, the three agents named, no state record. They are found by name and closed like any worker;
    # the tab goes with its last pane, and the one tab that is left is the new one (no extra tab, no stray shell).
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert {"w9:p70", "w9:p71", "w9:p72"} <= set(closes(st))
    assert "w9:t5" not in st["tabs"] and set(st["tabs"]) == {"w9:t1", L5_TAB} and lane5_tabs(st) == {L5_TAB: "MML Lane 5"}
    assert tab_shape(st, L5_TAB) == ("right", 0.5, "w9:p13", ("down", 0.5, "w9:p14", "w9:p15"))
    assert [agent_pane(st, n) for n in HAND_MADE] == ["w9:p13", "w9:p14", "w9:p15"]
    assert not [p for p in st["panes"] if p in ("w9:p70", "w9:p71", "w9:p72")]
    assert not warns(proc)


def test_lane5_rerun_after_our_own_run_closes_the_recorded_panes_and_leaves_one_tab(tmp_path):
    proc, st = run_team(tmp_path, **LANE5)
    assert proc.returncode == 0, proc.stderr
    proc, st = run_again(tmp_path, lambda s: None)
    assert proc.returncode == 0, proc.stderr
    assert {"w9:p13", "w9:p14", "w9:p15"} <= set(closes(st))
    assert len(lane5_tabs(st)) == 1 and set(st["tabs"]) == {"w9:t1", next(iter(lane5_tabs(st)))}
    (tab,) = lane5_tabs(st)
    assert len(leaves_of(st["tabs"][tab])) == 3 and tab_shape(st, tab)[0] == "right"
    assert not [a for a in st["agents"] if a["name"] in HAND_MADE and a["pane_id"] not in leaves_of(st["tabs"][tab])]


def leaves_of(node):
    return [node] if isinstance(node, str) else leaves_of(node["a"]) + leaves_of(node["b"])


LANE5_MEMBERS = [
    # (id, run_team switches, env, expected tab shape (None: no tab))
    ("no-coder5", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_CODER5": "0"}, ("down", 0.5, "w9:p13", "w9:p14")),
    ("no-reviewer4", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_REVIEWER4": "0"}, ("right", 0.5, "w9:p13", "w9:p14")),
    ("no-reviewer5", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_REVIEWER5": "0"}, ("right", 0.5, "w9:p13", "w9:p14")),
    ("coder5-only", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}, "w9:p13"),
    ("reviewer4-only", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_CODER5": "0", "MML_REVIEWER5": "0"}, "w9:p13"),
    ("reviewer5-only", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_CODER5": "0", "MML_REVIEWER4": "0"}, "w9:p13"),
    ("all-off", dict(coder5="ok", reviewer4=True, reviewer5=True), {"MML_CODER5": "0", "MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}, None),
]


@pytest.mark.parametrize("switches,env,tree", [c[1:] for c in LANE5_MEMBERS], ids=[c[0] for c in LANE5_MEMBERS])
def test_lane5_members_that_are_off_leave_the_others_in_the_tab(tmp_path, switches, env, tree):
    proc, st = run_team(tmp_path, env_extra=env, **switches)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == MAIN_ONLY   # the main tab never changes
    if tree is None:
        assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1"}
        assert "mml-coder5 disabled (MML_CODER5=0)" in proc.stderr and "mml-reviewer4 disabled (MML_REVIEWER4=0)" in proc.stderr
        return
    (create,) = tab_creates(st)
    assert set(st["tabs"]) == {"w9:t1", L5_TAB} and tab_shape(st, L5_TAB) == tree
    want = [n for n, var in (("mml-coder5", "MML_CODER5"), ("mml-reviewer4", "MML_REVIEWER4"), ("mml-reviewer5", "MML_REVIEWER5")) if env.get(var) != "0"]
    assert sorted(a["name"] for a in st["agents"] if a["name"] in HAND_MADE) == sorted(want)
    # the tab's root pane is the first member's: a coder starts in its worktree, a reviewer in ours
    assert opt(create, "--cwd") == str(tmp_path / ("MML1-swfix" if "mml-coder5" in want else "main"))
    assert opt(create, "--env") == ("MML_ROLE=coder" if "mml-coder5" in want else "MML_ROLE=reviewer")
    assert not resizes(st)


# ---- coder4 in lane 5's tab (user 2026-10-23): the left column is coder5 over coder4, the right one reviewer4 over reviewer5

LANE5_C4 = dict(coder4="ok", **LANE5)
L5_C4_FULL = ("right", 0.5, ("down", 0.5, "w9:p13", "w9:p16"), ("down", 0.5, "w9:p14", "w9:p15"))   # coder5/coder4 | reviewer4/reviewer5


def test_lane5_with_coder4_puts_coder4_under_coder5(tmp_path):
    proc, st = run_team(tmp_path, **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert not warns(proc)
    (create,) = tab_creates(st)   # the root pane is coder5's, as without coder4
    assert create[2:] == ["--workspace", "w9", "--label", "MML Lane 5", "--cwd", str(tmp_path / "MML1-swfix"), "--env", "MML_ROLE=coder", "--no-focus"]
    assert tab_shape(st) == MAIN_ONLY and tab_shape(st, L5_TAB) == L5_C4_FULL and not resizes(st)
    # the splits: reviewer4 right of coder5 (full height), reviewer5 under reviewer4, then coder4 under coder5
    r4, r5, c4 = splits_of(st)[2:]
    assert [(opt(c, "--pane"), opt(c, "--direction"), opt(c, "--ratio")) for c in (r4, r5, c4)] == [
        ("w9:p13", "right", "0.5"), ("w9:p14", "down", "0.5"), ("w9:p13", "down", "0.5")]
    assert opt(c4, "--cwd") == str(tmp_path / "MML1-lane4") and opt(c4, "--env") == "MML_ROLE=coder"
    assert [agent_pane(st, n) for n in ("mml-coder5", "mml-reviewer4", "mml-reviewer5", "mml-coder4")] == ["w9:p13", "w9:p14", "w9:p15", "w9:p16"]
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder4"]]
    assert opt(start, "--pane") == "w9:p16" and start[start.index("--") + 1:][:4] == ["--model", "claude-opus-5-5", "--effort", "high"]
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-reviewer", "mml-coder5", "mml-reviewer4", "mml-reviewer5", "mml-coder4"]
    assert "coder4=w9:p16" in proc.stderr.splitlines()[-1] and "coder5=w9:p13 reviewer4=w9:p14 reviewer5=w9:p15" in proc.stderr.splitlines()[-1]
    panes = rects(st["tabs"][L5_TAB], (0, 0, 187, 60))
    assert panes["w9:p13"][2] in (93, 94) and panes["w9:p16"][2] == panes["w9:p13"][2]                 # the left column: half the width
    assert abs(panes["w9:p13"][3] - panes["w9:p16"][3]) <= 1 and panes["w9:p13"][3] + panes["w9:p16"][3] == 60   # coder5 over coder4: halves
    assert_every_write_follows_a_read_of_its_pane(st)


LANE5_C4_MEMBERS = [
    # (id, env, expected tab shape, the pane of each lane-5 agent); the tab's root pane is the first member's (p13)
    ("no-coder5", {"MML_CODER5": "0"}, ("right", 0.5, "w9:p13", ("down", 0.5, "w9:p14", "w9:p15")),
     {"mml-coder4": "w9:p13", "mml-reviewer4": "w9:p14", "mml-reviewer5": "w9:p15"}),
    ("coder5-and-coder4-only", {"MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}, ("down", 0.5, "w9:p13", "w9:p14"),
     {"mml-coder5": "w9:p13", "mml-coder4": "w9:p14"}),
    ("no-reviewer5", {"MML_REVIEWER5": "0"}, ("right", 0.5, ("down", 0.5, "w9:p13", "w9:p15"), "w9:p14"),
     {"mml-coder5": "w9:p13", "mml-reviewer4": "w9:p14", "mml-coder4": "w9:p15"}),
    ("coder4-and-reviewer5-only", {"MML_CODER5": "0", "MML_REVIEWER4": "0"}, ("right", 0.5, "w9:p13", "w9:p14"),
     {"mml-coder4": "w9:p13", "mml-reviewer5": "w9:p14"}),
    ("coder4-only", {"MML_CODER5": "0", "MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}, "w9:p13", {"mml-coder4": "w9:p13"}),
]


@pytest.mark.parametrize("env,tree,where", [c[1:] for c in LANE5_C4_MEMBERS], ids=[c[0] for c in LANE5_C4_MEMBERS])
def test_lane5_with_coder4_and_members_that_are_off(tmp_path, env, tree, where):
    proc, st = run_team(tmp_path, env_extra=env, **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st) == MAIN_ONLY and not resizes(st)
    (create,) = tab_creates(st)
    assert tab_shape(st, L5_TAB) == tree
    assert {n: agent_pane(st, n) for n in ("mml-coder5", "mml-coder4", "mml-reviewer4", "mml-reviewer5") if agent_pane(st, n)} == where
    # the tab's root pane is the first member's: coder5, else coder4 (its worktree, as a coder), else a reviewer
    first = "mml-coder5" if "mml-coder5" in where else "mml-coder4"
    assert opt(create, "--cwd") == str(tmp_path / ("MML1-swfix" if first == "mml-coder5" else "MML1-lane4")) and opt(create, "--env") == "MML_ROLE=coder"
    assert where[first] == "w9:p13"


@pytest.mark.parametrize("kind", ["missing", "not_worktree", "wrong_branch"])
def test_a_coder4_worktree_problem_leaves_lane5_without_it(tmp_path, kind):
    proc, st = run_team(tmp_path, coder4=kind, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "without mml-coder4" in proc.stderr and agent_pane(st, "mml-coder4") is None
    assert tab_shape(st, L5_TAB) == L5_FULL and "coder4=<none>" in proc.stderr.splitlines()[-1]


def test_a_coder4_start_failure_in_lane5_closes_its_pane_and_leaves_the_others(tmp_path):
    proc, st = run_team(tmp_path, start_fail_names=["mml-coder4"], **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder4 (non-fatal)" in proc.stderr and "WARN: mml-coder4 did not start; closing its new pane w9:p16" in proc.stderr
    assert closes(st) == ["w9:p16"] and "w9:p16" not in st["panes"] and agent_pane(st, "mml-coder4") is None
    assert "w9:p16" not in records(tmp_path) and "mml-coder4" not in records(tmp_path)
    assert tab_shape(st, L5_TAB) == L5_FULL    # coder5 | reviewer4 / reviewer5: coder5 has its full height back
    assert [agent_pane(st, n) for n in ("mml-coder5", "mml-reviewer4", "mml-reviewer5")] == ["w9:p13", "w9:p14", "w9:p15"]
    assert "coder4=<none>" in proc.stderr.splitlines()[-1]


def test_a_coder4_brief_failure_in_lane5_keeps_its_pane(tmp_path):
    proc, st = run_team(tmp_path, brief_fail_names=["mml-coder4"], **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not brief mml-coder4 (non-fatal)" in proc.stderr and not closes(st)
    assert agent_pane(st, "mml-coder4") == "w9:p16" and "mml-coder4 w9:p16 term_16\n" in records(tmp_path)


def test_a_lane5_rerun_closes_the_old_coder4_with_the_other_lane5_panes(tmp_path):
    # the hand-made tab holds coder4 too (found by name, closed with the others); the rebuilt tab has the same shape
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE + ("mml-coder4",), **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert {"w9:p70", "w9:p71", "w9:p72", "w9:p73"} <= set(closes(st))
    assert len(lane5_tabs(st)) == 1 and tab_shape(st, next(iter(lane5_tabs(st)))) == L5_C4_FULL
    assert [agent_pane(st, n) for n in ("mml-coder5", "mml-coder4")] == ["w9:p13", "w9:p16"]


def test_an_old_coder4_pane_that_cannot_be_closed_is_a_lane5_warn_and_the_main_team_comes_up(tmp_path):
    # coder4 is a lane-5 worker: an old pane of it that cannot be closed blocks lane 5 (kept, with its record) and never the main team
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN + [("mml-coder4", "w9:p71")], close_fail_panes=["w9:p71"], **LANE5_C4)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: existing mml-coder4 pane w9:p71 could not be closed safely" in proc.stderr
    assert {"w9:p80", "w9:p81"} <= set(closes(st)) and not tab_creates(st) and "w9:p71" in st["panes"]
    assert tab_shape(st) == MAIN_ONLY


@pytest.mark.parametrize("kind", ["missing", "not_worktree", "wrong_branch"])
def test_a_coder5_worktree_problem_warns_and_the_reviewers_are_still_built(tmp_path, kind):
    proc, st = run_team(tmp_path, coder5=kind, reviewer4=True, reviewer5=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN" in proc.stderr and "without mml-coder5" in proc.stderr
    assert agent_pane(st, "mml-coder5") is None
    assert tab_shape(st, L5_TAB) == ("down", 0.5, "w9:p13", "w9:p14")   # reviewer4 over reviewer5, alone in the tab
    assert [agent_pane(st, n) for n in ("mml-reviewer4", "mml-reviewer5")] == ["w9:p13", "w9:p14"]
    assert "coder5=<none> reviewer4=w9:p13 reviewer5=w9:p14" in proc.stderr.splitlines()[-1]


def test_coder5_in_the_orchestrators_own_checkout_is_a_warn(tmp_path):
    proc, st = run_team(tmp_path, coder5="ok", reviewer4=True, env_extra={"CLAUDE_PROJECT_DIR": str(tmp_path / "MML1-swfix")})
    assert proc.returncode == 0, proc.stderr
    assert "the coder5 worktree is our own working directory; building the team without mml-coder5" in proc.stderr
    assert agent_pane(st, "mml-coder5") is None and agent_pane(st, "mml-reviewer4") == "w9:p13"


def records(tmp_path):
    return (tmp_path / "cache" / "mml-team.panes").read_text()


def test_a_reviewer4_start_failure_is_a_warn_and_its_pane_is_closed_at_once(tmp_path):
    proc, st = run_team(tmp_path, start_fail_names=["mml-reviewer4"], **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer4:" in proc.stderr and "mml-reviewer4 could not be brought up (non-fatal)" in proc.stderr
    assert "WARN: mml-reviewer4 did not start; closing its new pane w9:p14" in proc.stderr
    # no shell is left in its slot: the pane is closed, forgotten, and the completion line says <none>
    assert closes(st) == ["w9:p14"] and "w9:p14" not in st["panes"] and agent_pane(st, "mml-reviewer4") is None
    assert "w9:p14" not in records(tmp_path) and "mml-reviewer4" not in records(tmp_path)
    assert "coder5=w9:p13 reviewer4=<none> reviewer5=w9:p15" in proc.stderr.splitlines()[-1]
    # coder5, reviewer5 and the main team are fine
    assert [agent_pane(st, n) for n in ("mml-coder", "mml-reviewer", "mml-coder5", "mml-reviewer5")] == ["w9:p11", "w9:p12", "w9:p13", "w9:p15"]
    briefed = {c[2] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]}
    assert {"mml-coder", "mml-reviewer", "mml-coder5", "mml-reviewer5"} <= briefed
    assert tab_shape(st) == MAIN_ONLY and tab_shape(st, L5_TAB) == ("right", 0.5, "w9:p13", "w9:p15")


def test_a_coder5_start_failure_is_a_warn_and_its_pane_is_closed_at_once(tmp_path):
    proc, st = run_team(tmp_path, start_fail_names=["mml-coder5"], **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder5 (non-fatal)" in proc.stderr and "WARN: mml-coder5 did not start; closing its new pane w9:p13" in proc.stderr
    assert closes(st) == ["w9:p13"] and "w9:p13" not in st["panes"] and agent_pane(st, "mml-coder5") is None
    assert "w9:p13" not in records(tmp_path)
    assert [agent_pane(st, n) for n in ("mml-reviewer4", "mml-reviewer5")] == ["w9:p14", "w9:p15"]
    assert tab_shape(st, L5_TAB) == ("down", 0.5, "w9:p14", "w9:p15") and "coder5=<none> reviewer4=w9:p14 reviewer5=w9:p15" in proc.stderr.splitlines()[-1]


@pytest.mark.parametrize("only,who", [("coder5", "mml-coder5"), ("reviewer4", "mml-reviewer4"), ("reviewer5", "mml-reviewer5")])
def test_the_only_lane5_member_failing_to_start_leaves_no_shell_and_no_tab(tmp_path, only, who):
    # the last lane-5 pane closing takes the tab with it: no lone shell tab is left behind
    env = {v: "0" for m, v in (("coder5", "MML_CODER5"), ("reviewer4", "MML_REVIEWER4"), ("reviewer5", "MML_REVIEWER5")) if m != only}
    proc, st = run_team(tmp_path, start_fail_names=[who], env_extra=env, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert closes(st) == ["w9:p13"] and "w9:p13" not in st["panes"]
    assert set(st["tabs"]) == {"w9:t1"} and not lane5_tabs(st) and tab_shape(st) == MAIN_ONLY
    assert "w9:p13" not in records(tmp_path)
    lane5_off_in_the_log(proc)


@pytest.mark.parametrize("who,pane,field", [("mml-coder5", "w9:p13", "coder5"), ("mml-reviewer4", "w9:p14", "reviewer4")])
def test_a_lane5_start_failure_whose_pane_cannot_be_closed_keeps_the_record_and_clears_the_variables(tmp_path, who, pane, field):
    proc, st = run_team(tmp_path, start_fail_names=[who], close_fail_panes=[pane], **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert f"WARN: pane {pane} of {who} could not be closed safely; its record is kept for the next run" in proc.stderr
    assert pane in st["panes"] and f"{who} {pane} term_{pane.split('p')[-1]}\n" in records(tmp_path)
    assert f"{field}=<none>" in proc.stderr.splitlines()[-1] and agent_pane(st, who) is None


def test_a_lane5_reviewer_that_started_but_failed_its_brief_keeps_its_pane(tmp_path):
    # only a start that never succeeded closes the pane: a running agent is not closed because its brief failed
    proc, st = run_team(tmp_path, brief_fail_names=["mml-reviewer4"], **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer4 could not be brought up (non-fatal)" in proc.stderr and "did not start" not in proc.stderr
    assert not closes(st) and agent_pane(st, "mml-reviewer4") == "w9:p14"
    assert "reviewer4=w9:p14" in proc.stderr.splitlines()[-1] and "mml-reviewer4 w9:p14 term_14\n" in records(tmp_path)


def test_a_failed_tab_create_is_a_warn_and_the_main_team_comes_up(tmp_path):
    proc, st = run_team(tmp_path, tab_create_fails=True, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: herdr tab create (MML Lane 5) (non-fatal)" in proc.stderr and "lane 5 could not be built (non-fatal)" in proc.stderr
    assert set(st["tabs"]) == {"w9:t1"} and tab_shape(st) == MAIN_ONLY
    assert [agent_pane(st, n) for n in ("mml-coder", "mml-reviewer")] == ["w9:p11", "w9:p12"]
    assert all(agent_pane(st, n) is None for n in HAND_MADE)
    assert "coder5=<none> reviewer4=<none> reviewer5=<none>" in proc.stderr.splitlines()[-1]


@pytest.mark.parametrize("fail_index,made", [(2, 1), (3, 2)])
def test_a_lane5_split_failure_closes_what_lane5_made_and_the_tab_with_it(tmp_path, fail_index, made):
    proc, st = run_team(tmp_path, split_fails=[fail_index], **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5:" in proc.stderr and f"closing the {made} pane(s) it made" in proc.stderr
    assert set(closes(st)) == {"w9:p13", "w9:p14"}.__class__(["w9:p13", "w9:p14"][:made])
    assert set(st["tabs"]) == {"w9:t1"} and not lane5_tabs(st)    # no empty tab, no stray shell
    assert tab_shape(st) == MAIN_ONLY and all(agent_pane(st, n) is None for n in HAND_MADE)


@pytest.mark.parametrize("mode", ["fail", "invalid"])
def test_an_unusable_tab_list_is_a_warn_and_makes_nothing(tmp_path, mode):
    proc, st = run_team(tmp_path, tab_list_mode=mode, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: could not read the tab list of workspace w9 (non-fatal)" in proc.stderr
    assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1"} and tab_shape(st) == MAIN_ONLY


def test_a_new_tab_whose_root_pane_has_no_terminal_id_is_read_back(tmp_path):
    proc, st = run_team(tmp_path, tab_create_mode="no_terminal", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st, L5_TAB) == L5_FULL and not warns(proc)


def test_a_new_tab_that_is_not_the_one_asked_for_is_a_warn_and_is_closed_again(tmp_path):
    proc, st = run_team(tmp_path, tab_create_mode="wrong_label", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "lane 5 could not be built (non-fatal)" in proc.stderr
    assert tab_shape(st) == MAIN_ONLY and all(agent_pane(st, n) is None for n in HAND_MADE)
    # its root pane was recorded at once, so it is closed again, and the tab with it
    assert "w9:p13" in closes(st) and "w9:p13" not in st["panes"]
    assert not [t for t in st["tabs"] if t != "w9:t1"]


def test_a_foreign_shell_in_the_lane5_tab_is_left_alone_and_the_tab_is_reused(tmp_path):
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, lane5_foreign="shell", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1", "w9:t5"} and lane5_tabs(st) == {"w9:t5": "MML Lane 5"}   # reused: no extra tab
    assert {"w9:p70", "w9:p71", "w9:p72"} <= set(closes(st)) and "w9:p79" not in closes(st) and "w9:p79" in st["panes"]
    assert "leaving them alone" in proc.stderr and "w9:p79" in proc.stderr
    # nothing but a split is done to the foreign pane (no close, no rename, no agent start, no prompt, no resize)
    assert [c[:2] for c in st["calls"] if "w9:p79" in c and c[:2] not in (["pane", "get"], ["agent", "get"], ["pane", "list"])] == [["pane", "split"]]
    assert sorted(leaves_of(st["tabs"]["w9:t5"])).count("w9:p79") == 1 and len(leaves_of(st["tabs"]["w9:t5"])) == 4
    ours = {n: agent_pane(st, n) for n in HAND_MADE}
    assert all(ours[n] in leaves_of(st["tabs"]["w9:t5"]) for n in HAND_MADE) and None not in ours.values()
    assert not resizes(st)    # a split that also holds the user's pane is the user's: never judged


def test_a_foreign_shell_alone_in_the_lane5_tab_is_reused_too(tmp_path):
    proc, st = run_team(tmp_path, lane5_foreign="shell", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1", "w9:t5"} and "w9:p79" in st["panes"] and "w9:p79" not in closes(st)
    assert len(leaves_of(st["tabs"]["w9:t5"])) == 4 and not warns(proc)


def test_a_foreign_agent_in_the_lane5_tab_is_not_split_and_lane5_is_a_warn(tmp_path):
    proc, st = run_team(tmp_path, lane5_foreign="agent", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: no pane of tab w9:t5 can be split to make room" in proc.stderr
    assert "w9:p79" in st["panes"] and not [c for c in st["calls"] if c[:2] in (["pane", "split"], ["pane", "close"]) and "w9:p79" in c]
    assert not tab_creates(st) and agent_pane(st, "someone") == "w9:p79" and tab_shape(st) == MAIN_ONLY


def test_two_tabs_with_the_label_are_ambiguous_and_none_is_touched(tmp_path):
    proc, st = run_team(tmp_path, lane5_foreign="shell", lane5_second_tab=True, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "more than one tab of workspace w9 is labelled \"MML Lane 5\"" in proc.stderr
    assert not tab_creates(st) and set(st["tabs"]) == {"w9:t1", "w9:t5", "w9:t6"}
    assert not [c for c in closes(st) if c in ("w9:p78", "w9:p79")] and tab_shape(st) == MAIN_ONLY


def test_the_orchestrators_own_tab_is_never_taken_for_lane5s(tmp_path):
    # the orchestrator's tab carries the label (a user's rename): it is not lane 5's, so a tab of its own is made
    proc, st = run_team(tmp_path, own_tab_label="MML Lane 5", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert len(tab_creates(st)) == 1 and tab_shape(st, L5_TAB) == L5_FULL and tab_shape(st) == MAIN_ONLY
    assert not [c for c in closes(st) if c in ("w9:p1",)]


def test_a_pane_of_another_workspace_is_never_the_lane5_anchor(tmp_path):
    # a tab of the same label in ANOTHER workspace holds a real pane (w8:p5): `tab list --workspace w9` does not show it, so lane 5 makes
    # its own tab and nothing is ever said to the foreign pane
    proc, st = run_team(tmp_path, other_ws=True, **LANE5)
    assert proc.returncode == 0, proc.stderr
    (call,) = [c for c in st["calls"] if c[:2] == ["tab", "list"]]
    assert call == ["tab", "list", "--workspace", "w9"]
    assert len(tab_creates(st)) == 1 and tab_shape(st, L5_TAB) == L5_FULL and not warns(proc)
    assert st["tabs"]["w8:t1"] == "w8:p5" and "w8:p5" in st["panes"]
    assert not [c for c in st["calls"] if "w8:p5" in c and c[:2] not in (["pane", "get"], ["agent", "get"])]   # read (the automater scan), never written


def test_lane5_layout_is_equalised_by_resizing_the_panes_at_the_off_splits(tmp_path):
    # split indexes: 0 coder, 1 reviewer, 2 reviewer4 (right of coder5), 3 reviewer5 (under reviewer4)
    proc, st = run_team(tmp_path, ratio_override={2: 0.8, 3: 0.7}, **LANE5)
    assert proc.returncode == 0, proc.stderr
    rs = [(opt(c, "--pane"), opt(c, "--direction"), round(float(opt(c, "--amount")), 4)) for c in resizes(st)]
    assert rs == [("w9:p13", "left", 0.3), ("w9:p14", "up", 0.2)]
    assert tab_shape(st, L5_TAB) == L5_FULL and tab_shape(st) == MAIN_ONLY
    assert "lane 5 layout: split" in proc.stderr
    assert_every_write_follows_a_read_of_its_pane(st)


def test_lane5_layout_fix_failure_is_a_warn_and_lane5_carries_on(tmp_path):
    proc, st = run_team(tmp_path, ratio_override={2: 0.8}, resize_fails=True, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5 layout: herdr pane resize failed" in proc.stderr
    assert [agent_pane(st, n) for n in HAND_MADE] == ["w9:p13", "w9:p14", "w9:p15"]


def test_a_later_fatal_failure_closes_the_lane5_panes_too(tmp_path):
    proc, st = run_team(tmp_path, brief_failures=[{"code": "agent_prompt_timeout"}], **LANE5)
    assert proc.returncode != 0
    assert {"w9:p13", "w9:p14", "w9:p15"} <= set(closes(st)) and set(st["tabs"]) == {"w9:t1"}


def test_the_main_grid_with_every_lane_is_unchanged_by_lane5(tmp_path):
    # the full main team, lane 5 off (the default) and on: the main tab's tree, splits and resizes are identical
    off = tmp_path / "off"
    off.mkdir()
    proc, st_off = run_team(off, coder2="ok", coder3="ok", coder4="ok", reviewer2=True, reviewer3=True)
    assert proc.returncode == 0, proc.stderr
    on = tmp_path / "on"
    on.mkdir()
    proc, st_on = run_team(on, coder2="ok", coder3="ok", coder4="ok", reviewer2=True, reviewer3=True, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert tab_shape(st_on) == tab_shape(st_off)
    def key(st):  # (pane, direction, ratio, env) of the main tab's six splits; the directories differ with the test directory
        return [(opt(c, "--pane"), opt(c, "--direction"), opt(c, "--ratio"), opt(c, "--env")) for c in splits_of(st)[:6]]
    # lane 5 on adds three splits (reviewer4 right of coder5, reviewer5 under it, coder4 under coder5: coder5 is the tab's root pane)
    assert key(st_on) == key(st_off) and len(splits_of(st_on)) == 9 and resizes(st_on) == resizes(st_off) == []


def test_lane5_orphans_are_closed_by_record_and_kept_when_the_worker_is_off(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=[("mml-reviewer4", "w9:p90")], orphans=[("mml-reviewer4", "w9:p90", "term_90")],
                        coder5="ok", reviewer4=True, reviewer5=True)
    assert proc.returncode == 0, proc.stderr
    assert "w9:p90" in closes(st)
    off = tmp_path / "off"
    off.mkdir()
    proc, st = run_team(off, extra_agents=[("mml-reviewer4", "w9:p90")], orphans=[("mml-reviewer4", "w9:p90", "term_90")],
                        coder5="ok", reviewer4=False, reviewer5=True)
    assert proc.returncode == 0, proc.stderr
    assert "w9:p90" not in closes(st) and "leaving recorded mml-reviewer4 pane w9:p90 alone (mml-reviewer4 is not part of this run)" in proc.stderr
    assert "mml-reviewer4 w9:p90 term_90\n" in (off / "cache" / "mml-team.panes").read_text()


# ---- r2 review fixes (m7-teamlane5-r1-review.md) ----

OLD_MAIN = [("mml-coder", "w9:p80"), ("mml-reviewer", "w9:p81")]   # the previous run's main workers, found by name and closed


def main_team_is_up(proc, st):
    """The main team came up beside whatever lane 5 did: the old main workers are gone, new ones are started."""
    assert proc.returncode == 0, proc.stderr
    assert {"w9:p80", "w9:p81"} <= set(closes(st)) and "w9:p80" not in st["panes"] and "w9:p81" not in st["panes"]
    assert [agent_pane(st, n) for n in ("mml-coder", "mml-reviewer")] == ["w9:p11", "w9:p12"]
    assert tab_shape(st) == MAIN_ONLY and not tab_creates(st)


def lane5_off_in_the_log(proc):
    assert "coder5=<none> reviewer4=<none> reviewer5=<none>" in proc.stderr.splitlines()[-1]


@pytest.mark.parametrize("how", ["lookup", "close"])
def test_an_old_lane5_pane_that_cannot_be_cleared_is_a_warn_and_the_main_team_comes_up(tmp_path, how):
    # P1: reviewer4's old pane (hand-made tab, no record) cannot be proven (its `agent get` is unusable) or its close fails
    kw = dict(agent_get_modes={"w9:p71": "invalid_json"}) if how == "lookup" else dict(close_fail_panes=["w9:p71"])
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, extra_agents=OLD_MAIN, extra_in_tab=True, **kw, **LANE5)
    main_team_is_up(proc, st)
    assert "WARN: lane 5: existing mml-reviewer4 pane w9:p71 could not be closed safely" in proc.stderr
    assert "building the team without lane 5 this run" in proc.stderr
    # coder5 (before it in the order) was cleared; reviewer4's pane and the one after it are left alone; nothing is rebuilt
    assert "w9:p70" in closes(st) and "w9:p72" not in closes(st) and {"w9:p71", "w9:p72"} <= set(st["panes"])
    assert "leaving any existing mml-reviewer5 alone" in proc.stderr
    assert set(st["tabs"]) == {"w9:t1", "w9:t5"} and not [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder5"]]
    assert agent_pane(st, "mml-coder5") is None and agent_pane(st, "mml-reviewer5") == "w9:p72"
    lane5_off_in_the_log(proc)


def test_two_agents_holding_a_lane5_name_are_a_warn_and_the_main_team_comes_up(tmp_path):
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, extra_agents=OLD_MAIN + [("mml-reviewer4", "w9:p85")], **LANE5)
    main_team_is_up(proc, st)
    assert "WARN: lane 5: more than one agent holds the name mml-reviewer4" in proc.stderr
    assert "w9:p71" in st["panes"] and "w9:p85" in st["panes"]
    lane5_off_in_the_log(proc)


def test_a_lane5_orphan_that_cannot_be_closed_is_a_warn_keeps_its_record_and_the_main_team_comes_up(tmp_path):
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN + [("mml-reviewer4", "w9:p90")],
                        orphans=[("mml-reviewer4", "w9:p90", "term_90")], close_fail_panes=["w9:p90"], **LANE5)
    main_team_is_up(proc, st)
    # the name pass cannot close it either: the same WARN, and the orphan pass then keeps the record and the pane
    assert "WARN: lane 5: existing mml-reviewer4 pane w9:p90 could not be closed safely" in proc.stderr
    assert "w9:p90" in st["panes"]
    assert "mml-reviewer4 w9:p90 term_90\n" in (tmp_path / "cache" / "mml-team.panes").read_text()
    lane5_off_in_the_log(proc)


def test_an_orphan_pass_close_failure_of_a_lane5_pane_is_a_warn_keeps_its_record_and_the_main_team_comes_up(tmp_path):
    # the orphan is a bare shell with no agent name (w9:p999 in the stub): only the record finds it, and the close itself fails
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN, extra_in_tab=True, orphans=[("mml-reviewer5", "w9:p999", "term_999")],
                        close_fail_panes=["w9:p999"], **LANE5)
    main_team_is_up(proc, st)
    assert "closing orphaned mml-reviewer5 pane w9:p999" in proc.stderr
    assert "WARN: lane 5: orphan mml-reviewer5 pane w9:p999 could not be closed (non-fatal)" in proc.stderr
    assert "w9:p999" in st["panes"] and "mml-reviewer5 w9:p999 term_999\n" in (tmp_path / "cache" / "mml-team.panes").read_text()
    lane5_off_in_the_log(proc)


def an_unproven_lane5_orphan_blocks_lane5(proc, st, tmp_path, record):
    """Review P2 (r2): a lane-5 orphan kept for want of proof is an unresolved old pane: lane 5 is not rebuilt beside it."""
    main_team_is_up(proc, st)
    assert "WARN: lane 5:" in proc.stderr and "building the team without lane 5 this run" in proc.stderr
    assert record in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines(keepends=True)
    assert "w9:p999" in st["panes"] and "w9:p999" not in closes(st)
    # lane 5 is left alone entirely: the usable alternative anchor (the foreign shell of the lane-5 tab) is neither split nor closed
    assert set(st["tabs"]) == {"w9:t1", "w9:t5"} and tab_shape(st, "w9:t5") == "w9:p79" and "w9:p79" in st["panes"]
    assert not [c for c in st["calls"] if c[:2] == ["pane", "split"] and opt(c, "--pane") == "w9:p79"]
    assert not [c for c in st["calls"] if c[:2] == ["agent", "start"] and c[2] in HAND_MADE]
    assert all(agent_pane(st, n) is None for n in HAND_MADE)
    lane5_off_in_the_log(proc)


@pytest.mark.parametrize("role", ["mml-coder5", "mml-reviewer4", "mml-reviewer5"])
def test_a_lane5_orphan_whose_identity_is_unknown_blocks_lane5_and_keeps_the_main_team(tmp_path, role):
    # review P2: the orphan's `agent get` is unusable (identity unknown, kept); old main workers are replaced, lane 5 is not rebuilt
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN, extra_in_tab=True, lane5_foreign="shell",
                        orphans=[(role, "w9:p999", "term_999")], agent_get_modes={"w9:p999": "invalid_json"}, **LANE5)
    assert f"orphan {role} pane w9:p999 could not be proven ours" in proc.stderr
    an_unproven_lane5_orphan_blocks_lane5(proc, st, tmp_path, f"{role} w9:p999 term_999\n")


@pytest.mark.parametrize("mode", ["invalid_json", "panes_object", "missing_panes"])
def test_a_lane5_orphan_with_an_unusable_pane_inventory_blocks_lane5_and_keeps_the_main_team(tmp_path, mode):
    # review P2: the pane inventory itself is unusable, every record is kept; an enabled lane-5 record blocks lane 5
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN, extra_in_tab=True, lane5_foreign="shell",
                        orphans=[("mml-coder5", "w9:p999", "term_999")], pane_list_mode=mode, **LANE5)
    assert "the pane list is unusable" in proc.stderr
    assert "the pane list is unusable, so the old mml-coder5 pane w9:p999 could not be checked" in proc.stderr
    an_unproven_lane5_orphan_blocks_lane5(proc, st, tmp_path, "mml-coder5 w9:p999 term_999\n")


def test_an_unproven_orphan_of_a_main_or_disabled_worker_does_not_touch_lane5(tmp_path):
    # the other side of the review P2: an unknown main-worker orphan stays as it was, and a lane-5 record of a worker that is off
    # is the user's own pane (kept, no block); lane 5 (coder5, reviewer5) is built as usual
    proc, st = run_team(tmp_path, orphans=[("mml-coder", "w9:p999", "term_999")], agent_get_modes={"w9:p999": "invalid_json"},
                        coder5="ok", reviewer4=False, reviewer5=True)
    assert proc.returncode == 0, proc.stderr
    assert "could not be proven ours" in proc.stderr and "WARN: lane 5:" not in proc.stderr
    assert "mml-coder w9:p999 term_999\n" in (tmp_path / "cache" / "mml-team.panes").read_text()
    assert len(tab_creates(st)) == 1


@pytest.mark.parametrize("old,kw", [
    (("mml-coder", "w9:p80"), dict(agent_get_modes={"w9:p80": "invalid_json"})),
    (("mml-reviewer", "w9:p81"), dict(close_fail_panes=["w9:p81"])),
])
def test_an_old_main_worker_that_cannot_be_cleared_is_still_fatal_with_lane5_on(tmp_path, old, kw):
    # the main workers keep their fail-closed behaviour: nothing of the team is built beside a pane that was not cleared
    proc, st = run_team(tmp_path, extra_agents=OLD_MAIN, extra_in_tab=True, **kw, **LANE5)
    assert proc.returncode != 0
    assert f"FAILED: existing {old[0]} pane {old[1]} could not be closed safely" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] in (["agent", "start"], ["tab", "create"])]


@pytest.mark.parametrize("to_tab", ["w9:t1", "w8:t1"], ids=["to-the-orchestrators-tab", "to-another-workspace"])
@pytest.mark.parametrize("on_get", [1, 2], ids=["before-discovery-read", "between-discovery-and-split"])
def test_a_foreign_anchor_moved_to_another_tab_or_workspace_is_never_split(tmp_path, to_tab, on_get):
    # P1: the shell of the reused lane-5 tab (w9:p79) is moved away as one of its agent reads arrives: read 1 is the anchor
    # discovery's, read 2 the split's own guard. Its ids stay valid, only its fresh pane record says where it is now.
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, lane5_foreign="shell", other_ws=True,
                        move_pane={"pane": "w9:p79", "on_agent_get": on_get, "to_tab": to_tab}, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5:" in proc.stderr and "lane 5 could not be built (non-fatal)" in proc.stderr
    if on_get == 2:   # discovery passed; the split's final read refused
        assert "split mml-coder5: pane w9:p79 is in tab" in proc.stderr and "as expected; writing nothing" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "split"] and "w9:p79" in c]       # never split where it is now
    assert not [c for c in st["calls"] if c[:2] == ["agent", "start"] and c[2].startswith(("mml-coder5", "mml-reviewer4", "mml-reviewer5"))]
    assert not tab_creates(st) and "w9:p79" in st["panes"] and "w9:p79" not in closes(st)
    assert agent_pane(st, "mml-coder5") is None and agent_pane(st, "mml-reviewer4") is None
    main = MAIN_ONLY if to_tab == "w8:t1" else ("right", 0.5, MAIN_ONLY, "w9:p79")      # the orchestrator's tab gained the moved pane only
    assert tab_shape(st) == main and ("w9:p79" in leaves_of(st["tabs"][to_tab]))
    lane5_off_in_the_log(proc)


def test_a_lane5_split_target_that_leaves_the_lane5_tab_is_refused_too(tmp_path):
    # the tab check holds for every lane-5 split, not only the foreign anchor's: coder5's new root pane (w9:p13) is moved out
    # of the new tab as its agent is read before reviewer4 is split off it
    proc, st = run_team(tmp_path, move_pane={"pane": "w9:p13", "on_agent_get": 1, "to_tab": "w9:t1"}, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "split mml-reviewer4: pane w9:p13 is in tab 'w9:t1'" in proc.stderr and "lane 5 could not be built (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "split"] and "w9:p13" in c]


def test_a_tab_create_answer_without_a_root_pane_is_recovered_from_the_new_tab(tmp_path):
    # P2: `.result.tab` is valid, `.result.root_pane` is missing: the new tab's root pane is found by a strict inventory of that tab
    # (it holds exactly one pane, in our workspace, no agent on it) and used as coder5's: no untracked shell, no manual disposal
    proc, st = run_team(tmp_path, tab_create_mode="no_root_pane", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "gave no usable root pane; recovered it from the new tab w9:t101: w9:p13 (terminal term_13)" in proc.stderr
    assert not warns(proc) and not closes(st)
    assert len(tab_creates(st)) == 1 and set(st["tabs"]) == {"w9:t1", L5_TAB} and tab_shape(st, L5_TAB) == L5_FULL
    assert [agent_pane(st, n) for n in HAND_MADE] == ["w9:p13", "w9:p14", "w9:p15"]
    assert "mml-coder5 w9:p13 term_13\n" in records(tmp_path)
    assert_every_write_follows_a_read_of_its_pane(st)


@pytest.mark.parametrize("kw,mode", [
    (dict(pane_list_mode="invalid_json"), "no_root_pane"),                 # the inventory itself is unusable
    (dict(), "no_root_pane_extra"),                                        # the new tab holds two panes: which is the root is not certain
    (dict(pane_get_fails=["w9:p13"]), "no_terminal"),                       # a pane id without a terminal, and the pane cannot be read back
], ids=["inventory-unusable", "two-panes-in-the-new-tab", "root-unreadable"])
def test_a_root_pane_that_cannot_be_identified_is_a_warn_that_names_the_tab(tmp_path, kw, mode):
    # nothing can be closed safely without an identity; the only honest outcome is a WARN that names the tab for the user (the one
    # remaining case where a shell is not tracked), the main team up and lane 5 off
    proc, st = run_team(tmp_path, tab_create_mode=mode, **kw, **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: the new tab w9:t101 was made but its root pane could not be identified (it cannot be closed safely); close that tab by hand" in proc.stderr
    assert "lane 5 could not be built (non-fatal)" in proc.stderr and not closes(st)
    assert tab_shape(st) == MAIN_ONLY and all(agent_pane(st, n) is None for n in HAND_MADE)
    assert all(opt(c, "--pane") in ("w9:p1", "w9:p11") for c in splits_of(st))      # only the main grid was split
    assert not [c for c in st["calls"] if c[:2] == ["agent", "start"] and c[2] in HAND_MADE]
    lane5_off_in_the_log(proc)


# ---- the two live assumptions about the last pane of a tab (review of r1): herdr drops the tab with it (the default of the stub, what
# the script expects first), keeps the tab empty, or refuses to close it ----

def test_a_tab_herdr_kept_empty_after_its_last_pane_closed_is_a_warn_that_names_it_and_the_main_team_comes_up(tmp_path):
    # the rerun with today's hand-made panes: the three are closed (found by name); herdr keeps the emptied tab with its label. A pane can
    # not be made in a tab that has none (a split needs a pane, a tab create makes another tab), so lane 5 is a WARN naming the tab
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, extra_agents=OLD_MAIN, extra_in_tab=True, last_pane="keeps", **LANE5)
    main_team_is_up(proc, st)
    assert {"w9:p70", "w9:p71", "w9:p72"} <= set(closes(st)) and not [p for p in st["panes"] if p in ("w9:p70", "w9:p71", "w9:p72")]
    assert st["tabs"]["w9:t5"] is None and lane5_tabs(st) == {"w9:t5": "MML Lane 5"}     # kept, empty
    assert "WARN: lane 5: the tab w9:t5 (\"MML Lane 5\") exists but holds no pane (Herdr kept it after its last pane closed)" in proc.stderr
    assert "close tab w9:t5 by hand" in proc.stderr and "lane 5 could not be built (non-fatal)" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "start"] and c[2] in HAND_MADE]
    lane5_off_in_the_log(proc)
    # the user closes that tab; the next run builds lane 5 as usual (one tab, three panes)
    def user_closes_the_tab(s):
        del s["tabs"]["w9:t5"]
        del s["tab_labels"]["w9:t5"]
    proc, st = run_again(tmp_path, user_closes_the_tab)
    assert proc.returncode == 0, proc.stderr
    assert not warns(proc) and len(lane5_tabs(st)) == 1 and "w9:t5" not in st["tabs"]
    (tab,) = lane5_tabs(st)
    assert tab_shape(st, tab)[0] == "right" and len(leaves_of(st["tabs"][tab])) == 3


def test_a_tab_made_empty_by_a_lane5_cleanup_that_herdr_keeps_is_named_at_the_next_run(tmp_path):
    # the only lane-5 member fails to start, its pane is closed (as herdr is assumed to drop the tab, nothing is left): herdr keeps the
    # emptied tab instead, so the next run names it
    only = {"MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}
    proc, st = run_team(tmp_path, start_fail_names=["mml-coder5"], env_extra=only, last_pane="keeps", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert closes(st) == ["w9:p13"] and st["tabs"][L5_TAB] is None
    lane5_off_in_the_log(proc)
    proc, st = run_again(tmp_path, lambda s: s.update(start_fail_names=[]))
    assert proc.returncode == 0, proc.stderr
    assert f"WARN: lane 5: the tab {L5_TAB} (\"MML Lane 5\") exists but holds no pane" in proc.stderr
    assert agent_pane(st, "mml-coder") not in (None, "w9:p11")     # the main team was rebuilt beside it
    lane5_off_in_the_log(proc)


def test_a_refused_close_of_the_last_old_lane5_pane_is_a_warn_and_the_main_team_comes_up(tmp_path):
    # herdr refuses to close the last pane of a tab: the old coder5 and reviewer4 were cleared before it, reviewer5's is kept (finding 1's
    # WARN path), lane 5 is not rebuilt, the main team comes up
    proc, st = run_team(tmp_path, lane5_hand=HAND_MADE, extra_agents=OLD_MAIN, extra_in_tab=True, last_pane="refuses", **LANE5)
    main_team_is_up(proc, st)
    assert "w9:p72" in st["panes"] and agent_pane(st, "mml-reviewer5") == "w9:p72" and tab_shape(st, "w9:t5") == "w9:p72"
    assert "WARN: lane 5: existing mml-reviewer5 pane w9:p72 could not be closed safely" in proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["agent", "start"] and c[2] in HAND_MADE]
    lane5_off_in_the_log(proc)


def test_a_refused_close_of_a_lone_failed_start_pane_keeps_its_record_and_the_tab(tmp_path):
    # the first run's only member fails to start and herdr refuses to close the tab's last pane: the shell stays (a WARN says so, its
    # record is kept for the next run's orphan pass); the variables are cleared
    only = {"MML_REVIEWER4": "0", "MML_REVIEWER5": "0"}
    proc, st = run_team(tmp_path, start_fail_names=["mml-coder5"], env_extra=only, last_pane="refuses", **LANE5)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: pane w9:p13 of mml-coder5 could not be closed safely; its record is kept for the next run" in proc.stderr
    assert "w9:p13" in st["panes"] and "mml-coder5 w9:p13 term_13\n" in records(tmp_path)
    lane5_off_in_the_log(proc)
    # the next run: the record finds the shell, the close is refused again: a WARN, lane 5 is not rebuilt, the main team comes up
    proc, st = run_again(tmp_path, lambda s: s.update(start_fail_names=[]))
    assert proc.returncode == 0, proc.stderr
    assert "WARN: lane 5: orphan mml-coder5 pane w9:p13 could not be closed" in proc.stderr and "w9:p13" in st["panes"]
    assert "mml-coder5 w9:p13 term_13\n" in records(tmp_path)
    lane5_off_in_the_log(proc)


# ---- lane 6 (m7-workq1): the "MML Lane 6" tab: mml-coder6 (worktree $HOME/MML1-lane6 on lane6, Opus 5.5) on the left, mml-reviewer6 on the right,
# both at full height, split 0.5; built like lane 5's tab, after it. Failures are WARNs and drop lane 6 alone.

LANE6 = dict(coder6="ok", reviewer6=True)
L6_TAB = "w9:t101"   # alone, lane 6's tab is the first one `tab create` makes


def lane6_tabs(st):
    return {t: n for t, n in st["tab_labels"].items() if n == "MML Lane 6"}


def test_lane6_fresh_build_makes_the_tab_the_two_panes_and_the_briefs(tmp_path):
    proc, st = run_team(tmp_path, **LANE6)
    assert proc.returncode == 0, proc.stderr
    assert not warns(proc)
    (create,) = tab_creates(st)
    assert create[2:] == ["--workspace", "w9", "--label", "MML Lane 6", "--cwd", str(tmp_path / "MML1-lane6"), "--env", "MML_ROLE=coder", "--no-focus"]
    assert set(st["tabs"]) == {"w9:t1", L6_TAB} and lane6_tabs(st) == {L6_TAB: "MML Lane 6"} and not lane5_tabs(st)
    assert tab_shape(st, L6_TAB) == ("right", 0.5, "w9:p13", "w9:p14")
    assert tab_shape(st) == MAIN_ONLY
    (rv,) = splits_of(st)[2:]
    assert (opt(rv, "--pane"), opt(rv, "--direction"), opt(rv, "--ratio")) == ("w9:p13", "right", "0.5")
    assert opt(rv, "--cwd") == str(tmp_path / "main") and opt(rv, "--env") == "MML_ROLE=reviewer"
    assert [agent_pane(st, n) for n in ("mml-coder6", "mml-reviewer6")] == ["w9:p13", "w9:p14"]
    (start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder6"]]
    assert opt(start, "--kind") == "claude" and opt(start, "--pane") == "w9:p13"
    assert start[start.index("--") + 1:] == ["--model", "claude-opus-5-5", "--effort", "high", "-n", "MML Coder 6", "--remote-control", "MML Coder 6"]
    briefs = {c[2]: c[3] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "/rename" not in c[3]}
    assert "'Coder brief' and 'Coder 6 brief'" in briefs["mml-coder6"]
    assert briefs["mml-reviewer6"] == briefs["mml-reviewer"]
    (rev_start,) = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-reviewer6"]]
    assert opt(rev_start, "--kind") == "codex"
    titles = {a["name"]: a.get("terminal_title_stripped") for a in st["agents"]}
    assert titles["mml-reviewer6"] == "MML Reviewer 6 | MML1"
    roles = [line.split()[0] for line in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines()]
    assert roles == ["mml-coder", "mml-reviewer", "mml-coder6", "mml-reviewer6"]
    assert "coder6=w9:p13 reviewer6=w9:p14" in proc.stderr.splitlines()[-1]
    assert_every_write_follows_a_read_of_its_pane(st)


def test_lane6_is_off_unless_asked_and_the_final_line_says_none(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    assert "coder6=<none> reviewer6=<none>" in proc.stderr.splitlines()[-1] and not tab_creates(st)


def test_lane5_and_lane6_are_two_tabs_and_lane5_is_unchanged(tmp_path):
    proc, st = run_team(tmp_path, **LANE5, **LANE6)
    assert proc.returncode == 0, proc.stderr
    assert not warns(proc)
    assert len(tab_creates(st)) == 2
    assert tab_shape(st, L5_TAB) == L5_FULL
    (l6,) = lane6_tabs(st)
    assert l6 != L5_TAB and set(st["tabs"]) == {"w9:t1", L5_TAB, l6}
    assert sorted(leaves_of(st["tabs"][l6])) == ["w9:p16", "w9:p17"]
    assert [agent_pane(st, n) for n in ("mml-coder5", "mml-reviewer4", "mml-reviewer5", "mml-coder6", "mml-reviewer6")] == [f"w9:p{i}" for i in (13, 14, 15, 16, 17)]
    assert "coder6=w9:p16 reviewer6=w9:p17" in proc.stderr.splitlines()[-1]


@pytest.mark.parametrize("env,want", [({"MML_REVIEWER6": "0"}, ["mml-coder6"]), ({"MML_CODER6": "0"}, ["mml-reviewer6"])])
def test_lane6_with_one_member_off_leaves_the_other_alone_in_the_tab(tmp_path, env, want):
    proc, st = run_team(tmp_path, env_extra=env, **LANE6)
    assert proc.returncode == 0, proc.stderr
    assert [a["name"] for a in st["agents"] if a["name"] in ("mml-coder6", "mml-reviewer6")] == want
    assert tab_shape(st, L6_TAB) == "w9:p13"


def test_lane6_rerun_closes_the_recorded_panes_and_leaves_one_tab(tmp_path):
    proc, st = run_team(tmp_path, **LANE6)
    assert proc.returncode == 0, proc.stderr
    proc, st = run_again(tmp_path, lambda s: None)
    assert proc.returncode == 0, proc.stderr
    assert {"w9:p13", "w9:p14"} <= set(closes(st))
    assert len(lane6_tabs(st)) == 1 and len(leaves_of(st["tabs"][next(iter(lane6_tabs(st)))])) == 2


def test_lane6_without_its_worktree_is_a_warn_and_reviewer6_goes_alone(tmp_path):
    proc, st = run_team(tmp_path, coder6="missing", reviewer6=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: coder6 worktree" in proc.stderr and "building the team without mml-coder6" in proc.stderr
    assert agent_pane(st, "mml-coder6") is None and agent_pane(st, "mml-reviewer6") == "w9:p13"


def test_a_lane6_agent_that_does_not_start_closes_its_new_pane(tmp_path):
    proc, st = run_team(tmp_path, start_fail_names=["mml-coder6"], **LANE6)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder6" in proc.stderr and "lane 6's tab" in proc.stderr
    assert "w9:p13" in closes(st) and agent_pane(st, "mml-coder6") is None
    assert agent_pane(st, "mml-reviewer6") == "w9:p14"


# ---- model profiles per pane (m7-teammix1, user 2026-11-10): each coder and reviewer starts with the agent, model, effort and flags
# its pane has under the ACTIVE profile of config/team-profiles.yaml (tools/team_profile.py resolves it). The fixture is a copy of the
# live file of 2026-11-10 (active: mixed); a case switches the profile by rewriting its `active:` line.

PROFILES = (REPO / "tests" / "fixtures" / "team-profiles.yaml").read_text()
EVERYONE = dict(coder2="ok", coder3="ok", reviewer2=True, reviewer3=True, coder4="ok", coder6="ok", reviewer6=True, **LANE5)
ROLES = ["coder", "coder2", "coder3", "coder4", "coder5", "coder6",
         "reviewer", "reviewer2", "reviewer3", "reviewer4", "reviewer5", "reviewer6"]


def with_active(name):
    out = re.sub(r"(?m)^active: .*$", f"active: {name}", PROFILES)
    assert out != PROFILES or name == "mixed"
    return out


def title(role):
    base, n = ("MML Reviewer", role[8:]) if role.startswith("reviewer") else ("MML Coder", role[5:])
    return f"{base} {n}" if n else base


def claude_line(role, model="claude-opus-5-5"):
    return ("claude", ["--model", model, "--effort", "high", "-n", title(role), "--remote-control", title(role)])


def codex_coder_line(home):
    roots = f'sandbox_workspace_write.writable_roots=["{home}/MML1/.git/worktrees","{home}/.local/share/servbot"]'
    return ("codex", ["-m", "gpt-6.1-sol", "-c", "model_reasoning_effort=high", "-c", "model_auto_compact_token_limit=120000",
                      "-c", "service_tier=default", "--disable", "fast_mode", "-c", roots,
                      "-c", "sandbox_workspace_write.network_access=true"])


def codex_reviewer_line(model="gpt-6.1-sol", effort="medium"):
    return ("codex", ["-m", model, "-c", f"model_reasoning_effort={effort}", "-c", "model_auto_compact_token_limit=150000",
                      "-c", "service_tier=default", "--disable", "fast_mode"])


def start_lines(st):
    """{role: (kind, args after `--`)} of every `agent start` call (the last one per name)."""
    out = {}
    for c in st["calls"]:
        if c[:2] == ["agent", "start"] and c[2].startswith("mml-"):
            out[c[2][4:]] = (opt(c, "--kind"), c[c.index("--") + 1:])
    return out


def renames_of(st, name):
    return [c[3] for c in st["calls"] if c[:3] == ["agent", "prompt", name] and c[3].startswith("/rename")]


def test_profile_mixed_starts_each_of_the_twelve_panes_as_its_profile_says(tmp_path):
    proc, st = run_team(tmp_path, profiles=PROFILES, **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    assert "model profile: mixed (" in proc.stderr and "WARN" not in proc.stderr
    want = {r: codex_coder_line(tmp_path) for r in ("coder", "coder3", "coder4")}
    want.update({r: claude_line(r) for r in ("coder2", "coder5", "coder6", "reviewer", "reviewer2")})
    want.update({r: codex_reviewer_line() for r in ("reviewer3", "reviewer4", "reviewer5", "reviewer6")})
    assert start_lines(st) == want
    # a Codex pane has no -n: the Codex coders are renamed like the Codex reviewers; a Claude pane is not renamed
    for r in ROLES:
        assert renames_of(st, f"mml-{r}") == ([f"/rename {title(r)}"] if want[r][0] == "codex" else []), r
    # every worker is briefed after its start, and all twelve agents are up
    for r in ROLES:
        assert any(c[:3] == ["agent", "prompt", f"mml-{r}"] and "brief" in c[3] for c in st["calls"]), r
        assert agent_pane(st, f"mml-{r}") is not None, r


@pytest.mark.parametrize("source", ["file", "built-in"])
def test_profile_opus_and_the_built_in_lines_are_the_same(tmp_path, source):
    proc, st = run_team(tmp_path, profiles=with_active("opus") if source == "file" else None, **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    if source == "file":
        assert "model profile: opus (" in proc.stderr
    else:
        assert "note: no " in proc.stderr and "model profile: opus (built in)" in proc.stderr
    want = {r: claude_line(r) for r in ROLES if r.startswith("coder")}
    want.update({r: codex_reviewer_line() for r in ROLES if r.startswith("reviewer")})
    assert start_lines(st) == want
    assert all(renames_of(st, f"mml-coder{n}") == [] for n in ("", "2", "3", "4", "5", "6"))


def test_profile_classic_still_works(tmp_path):
    proc, st = run_team(tmp_path, profiles=with_active("classic"), **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    lines = start_lines(st)
    assert all(lines[r] == claude_line(r, "claude-sonnet-5-5") for r in ("coder", "coder2", "coder3", "coder4"))
    assert lines["coder5"] == claude_line("coder5") and lines["coder6"] == claude_line("coder6")
    assert all(lines[r] == codex_reviewer_line() for r in ROLES if r.startswith("reviewer"))


def test_profile_cross_still_works(tmp_path):
    proc, st = run_team(tmp_path, profiles=with_active("cross"), **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    lines = start_lines(st)
    assert all(lines[r] == codex_coder_line(tmp_path) for r in ROLES if r.startswith("coder"))
    assert all(lines[r] == claude_line(r) for r in ROLES if r.startswith("reviewer"))
    assert all(renames_of(st, f"mml-{r}") == [] for r in ROLES if r.startswith("reviewer"))
    assert all(renames_of(st, f"mml-{r}") == [f"/rename {title(r)}"] for r in ROLES if r.startswith("coder"))


def test_profile_mixed_keeps_the_environment_overrides_for_the_panes_that_still_match_them(tmp_path):
    env = {"MML_CODER_MODEL": "claude-x", "MML_CODER5_MODEL": "claude-five", "MML_REVIEWER_MODEL": "gpt-y",
           "MML_REVIEWER_EFFORT": "low"}
    proc, st = run_team(tmp_path, profiles=PROFILES, env_extra=env, **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    lines = start_lines(st)
    assert lines["coder2"] == claude_line("coder2", "claude-x")             # a Claude coder: MML_CODER_MODEL
    assert lines["coder"] == codex_coder_line(tmp_path)                     # a Codex coder: not a Claude model's pane
    assert lines["coder5"] == claude_line("coder5", "claude-five") and lines["coder6"] == claude_line("coder6")
    assert lines["reviewer3"] == codex_reviewer_line("gpt-y", "low")        # a Codex reviewer: MML_REVIEWER_MODEL / _EFFORT
    assert lines["reviewer"] == claude_line("reviewer")                     # a Claude reviewer: not a Codex model's pane


def test_built_in_lines_keep_the_environment_overrides(tmp_path):
    env = {"MML_CODER_MODEL": "claude-x", "MML_CODER6_MODEL": "claude-six", "MML_REVIEWER_EFFORT": "high"}
    proc, st = run_team(tmp_path, env_extra=env, **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    lines = start_lines(st)
    assert lines["coder"] == claude_line("coder", "claude-x") and lines["coder5"] == claude_line("coder5")
    assert lines["coder6"] == claude_line("coder6", "claude-six") and lines["reviewer2"] == codex_reviewer_line(effort="high")


@pytest.mark.parametrize("text,why", [
    ("active: nosuch\nprofiles:\n  opus: {}\n", "active profile 'nosuch'"),
    (PROFILES.replace("        mml-coder3: cross.coders", "        mml-coder3: cross"), "is not profile.group"),
    (PROFILES.replace("        mml-reviewer5: opus.reviewers\n", ""), "no entry for mml-reviewer5"),
    ("profiles: [\n", "not YAML"),
])
def test_an_unusable_profile_file_is_a_warn_and_the_built_in_lines_stand(tmp_path, text, why):
    proc, st = run_team(tmp_path, profiles=text, **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not resolve" in proc.stderr and why in proc.stderr and "model profile: opus (built in)" in proc.stderr
    assert start_lines(st)["coder"] == claude_line("coder") and start_lines(st)["reviewer"] == codex_reviewer_line()


def test_a_codex_extra_coder_whose_rename_fails_is_a_warn_and_is_not_briefed(tmp_path):
    proc, st = run_team(tmp_path, profiles=PROFILES, coder3="ok", brief_fail_names=["mml-coder3"])
    assert proc.returncode == 0, proc.stderr
    assert "WARN: could not start mml-coder3 (non-fatal)" in proc.stderr
    assert [c[3] for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder3"]] == ["/rename MML Coder 3"]
    assert agent_pane(st, "mml-reviewer") is not None and "team setup complete" in proc.stderr


def test_a_codex_coder_whose_rename_fails_ends_the_run(tmp_path):
    proc, st = run_team(tmp_path, profiles=PROFILES, brief_fail_names=["mml-coder"])
    assert proc.returncode != 0
    assert "FAILED: herdr agent prompt" in proc.stderr and "/rename" in proc.stderr


@pytest.mark.parametrize("name", ["mml-coder", "mml-coder3"])
def test_a_codex_coder_that_self_updates_at_start_is_restarted_like_a_reviewer(tmp_path, name):
    proc, st = run_team(tmp_path, profiles=PROFILES, coder3="ok",
                        start_failures_named={name: [{"code": "agent_not_running"}]})
    assert proc.returncode == 0, proc.stderr
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", name]]) == 2
    assert f"{name} process exited before it could start (likely a Codex self-update)" in proc.stderr
    assert start_lines(st)[name[4:]] == codex_coder_line(tmp_path) and agent_pane(st, name) is not None
    assert renames_of(st, name) == [f"/rename {title(name[4:])}"] and f"could not start {name}" not in proc.stderr


def test_a_codex_coder_that_keeps_exiting_at_start_ends_the_run_after_the_bounded_attempts(tmp_path):
    proc, st = run_team(tmp_path, profiles=PROFILES, start_failures_named={"mml-coder": [{"code": "agent_not_running"}] * 5})
    assert proc.returncode != 0
    assert len([c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder"]]) == 3
    assert "FAILED: herdr agent start mml-coder" in proc.stderr


def test_mml_coder_works_in_its_farmhits_worktree_and_reads_our_team_md(tmp_path):
    proc, st = run_team(tmp_path, coder="ok", profiles=PROFILES)
    assert proc.returncode == 0, proc.stderr
    coder = splits_of(st)[0]
    assert opt(coder, "--cwd") == str(tmp_path / "MML1-farmhits") and "mml-coder will work in" in proc.stderr
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder"] and "brief" in c[3]]
    assert str(tmp_path / "main" / "docs" / "team.md") in brief[3]
    reviewer = splits_of(st)[1]
    assert opt(reviewer, "--cwd") == str(tmp_path / "main")


@pytest.mark.parametrize("kind", ["wrong_branch", "not_worktree"])
def test_a_farmhits_worktree_problem_is_a_warn_and_mml_coder_starts_in_our_directory(tmp_path, kind):
    proc, st = run_team(tmp_path, coder=kind, coder2="ok")
    assert proc.returncode == 0, proc.stderr
    assert "WARN:" in proc.stderr and "mml-coder starts in" in proc.stderr
    assert opt(splits_of(st)[0], "--cwd") == str(tmp_path / "main")
    (brief,) = [c for c in st["calls"] if c[:3] == ["agent", "prompt", "mml-coder"] and "brief" in c[3]]
    assert brief[3].startswith("Read docs/team.md, section 'Coder brief'")


def test_team_profile_helper_show_lists_every_pane(tmp_path):
    f = tmp_path / "p.yaml"
    f.write_text(PROFILES)
    out = subprocess.run([sys.executable, str(REPO / "tools" / "team_profile.py"), "--file", str(f), "--show"],
                         capture_output=True, text=True, check=True, env={**os.environ, "HOME": "/h"}).stdout.splitlines()
    assert out[0] == "profile mixed" and len(out) == 16  # profile, nine coders and six reviewers
    assert out[9].startswith("mml-coder9: --kind codex ")
    assert out[9].partition(": ")[2] == out[8].partition(": ")[2]
    assert out[1].startswith("mml-coder: --kind codex -- -m gpt-6.1-sol ") and '"/h/MML1/.git/worktrees"' in out[1]
    missing = subprocess.run([sys.executable, str(REPO / "tools" / "team_profile.py"), "--file", str(tmp_path / "none.yaml")],
                             capture_output=True, text=True)
    assert missing.returncode == 3



# ---- the untracked overlay of per-day choices (m7-cfgsplit1, speedup 2026-11-26 item 4.3): config/team-profiles.yaml names
# config/local/team-profiles.local.yaml with `overlay:`; tools/team_profile.py lays it on top (mappings merge, other values replace), so
# today's `active` and per-pane picks never dirty the tracked file. A missing overlay is the file's own values; a broken one is exit 2.
WITH_OVERLAY = PROFILES.replace("\nprofiles:\n", "\noverlay: local/team-profiles.local.yaml\nprofiles:\n", 1)


def run_profile(path, *extra):
    return subprocess.run([sys.executable, str(REPO / "tools" / "team_profile.py"), "--file", str(path), "--show", *extra],
                          capture_output=True, text=True, env={**os.environ, "HOME": "/h"})


def test_team_profile_follows_the_overlay_and_a_missing_one_is_the_files_values(tmp_path):
    assert WITH_OVERLAY != PROFILES
    f = tmp_path / "config" / "team-profiles.yaml"
    f.parent.mkdir()
    f.write_text(WITH_OVERLAY)
    plain = tmp_path / "plain.yaml"
    plain.write_text(PROFILES)
    assert run_profile(f).stdout == run_profile(plain).stdout and run_profile(f).returncode == 0   # no overlay file yet: the tracked values
    ov = tmp_path / "config" / "local" / "team-profiles.local.yaml"
    ov.parent.mkdir()
    ov.write_text("active: opus\n")
    out = run_profile(f)
    assert out.returncode == 0 and out.stdout.splitlines()[0] == "profile opus" and out.stdout == run_profile(plain, "--profile", "opus").stdout
    # a per-pane pick of the overlay changes that pane only; the rest of the per_pane mapping stays the file's
    ov.write_text("profiles:\n  mixed:\n    coders:\n      per_pane:\n        mml-coder2: cross.coders\n")
    got, base = run_profile(f).stdout.splitlines(), run_profile(plain).stdout.splitlines()
    assert got[0] == "profile mixed" and got[2].startswith("mml-coder2: --kind codex -- -m gpt-6.1-sol ") and base[2].startswith("mml-coder2: --kind claude")
    assert [x for i, x in enumerate(got) if i != 2] == [x for i, x in enumerate(base) if i != 2]
    for bad in ("active: [unclosed", "- a list\n", "overlay: again.yaml\n"):
        ov.write_text(bad)
        r = run_profile(f)
        assert r.returncode == 2 and "team_profile:" in r.stderr, bad


def test_team_sh_starts_the_panes_as_the_overlay_says(tmp_path):
    proc, st = run_team(tmp_path, profiles=WITH_OVERLAY, profiles_overlay="active: opus\n", **EVERYONE)
    assert proc.returncode == 0, proc.stderr
    assert "model profile: opus (" in proc.stderr and "WARN" not in proc.stderr
    want = {r: claude_line(r) for r in ROLES if r.startswith("coder")}
    want.update({r: codex_reviewer_line() for r in ROLES if r.startswith("reviewer")})
    assert start_lines(st) == want


def test_the_tracked_profiles_and_the_installed_overlay_resolve_every_pane():
    """The tracked config/team-profiles.yaml with the overlay this checkout has (in ~/MML1 the installed one; none: the tracked values)."""
    f = REPO / "config" / "team-profiles.yaml"
    assert "\noverlay: local/team-profiles.local.yaml\n" in f.read_text()
    r = run_profile(f)
    assert r.returncode == 0, r.stderr
    assert len(r.stdout.splitlines()) == 16  # 15 panes + the profile line

ALL_ROLES = ["mml-coder", "mml-coder2", "mml-coder3", "mml-coder4", "mml-coder5", "mml-coder6",
             "mml-reviewer", "mml-reviewer2", "mml-reviewer3", "mml-reviewer4", "mml-reviewer5", "mml-reviewer6"]


def _intact_team(tmp_path, drop=None, move=None, rebuild="0", gone=(), unrecorded=(), all_enabled=False, env=None, unnamed=(),
                 **kw):
    """The state file records all twelve roles and the stub has each one live in its recorded pane, except `drop` and
    each of `gone` (not live at all), `move` (live in another pane than the recorded one) and each of `unrecorded` (no
    state-file record either). `all_enabled` makes every role part of the run (the five extra worktrees, the five extra
    reviewers); `env` adds switches (MML_REVIEWER3=0, ...). `unnamed` maps a role to the session title of the agent that
    still runs in its recorded pane but has lost its Herdr name (m7-teamheal1); other keywords go to run_team."""
    gone = set(gone) | ({drop} if drop else set()) | set(unnamed)
    recs = [(name, f"w9:p{200 + i}", f"term_{200 + i}") for i, name in enumerate(ALL_ROLES)]
    agents = [(name, "w9:p299" if name == move else pane) for name, pane, _ in recs if name not in gone]
    kw["extra_unnamed"] = [(pane, unnamed[name]) for name, pane, _ in recs if name in unnamed]
    recs = [r for r in recs if r[0] not in unrecorded]
    lanes = {}
    if all_enabled:
        lanes = {"coder2": "ok", "coder3": "ok", "coder4": "ok", "coder5": "ok", "coder6": "ok", "reviewer2": True,
                 "reviewer3": True, "reviewer4": True, "reviewer5": True, "reviewer6": True}
    return run_team(tmp_path, extra_agents=agents, orphans=recs, env_extra={"MML_TEAM_REBUILD": rebuild, **(env or {})},
                    **lanes, **kw)


def test_an_intact_team_is_not_rebuilt_without_MML_TEAM_REBUILD(tmp_path):
    proc, st = _intact_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    assert "team intact" in proc.stderr
    assert "closed" not in proc.stderr and "starting mml-" not in proc.stderr
    assert not starts(st) and not [c for c in st["calls"] if c[:2] == ["pane", "close"]]


def test_a_forced_rebuild_closes_and_recreates_every_worker(tmp_path):
    # (d) MML_TEAM_REBUILD=1 keeps today's close-and-recreate: the live coder and reviewer are closed and started again
    proc, st = _intact_team(tmp_path, rebuild="1")
    assert proc.returncode == 0, proc.stderr
    assert "team intact" not in proc.stderr and "heal" not in proc.stderr
    assert "closing existing mml-coder pane w9:p200" in proc.stderr and "closing existing mml-reviewer pane w9:p206" in proc.stderr
    assert {"w9:p200", "w9:p206"} <= set(closes(st))
    assert sorted(c[2] for c in st["calls"] if c[:2] == ["agent", "start"]) == ["mml-coder", "mml-reviewer"]


def _hook_env(tmp_path, exe):
    env = json.loads((tmp_path / "env.json").read_text())
    env.update({"MML_TEAM_PANE_EXE": exe, "MML_TEAM_REBUILD": "0"})
    return env


def _hook_log_tail(tmp_path):
    return (tmp_path / "cache" / "mml-team.log").read_text().split("hook fired")[-1]


def _assert_left_alone(tmp_path, proc, calls):
    assert proc.returncode == 0, proc.stderr
    assert "outside a Herdr pane" in _hook_log_tail(tmp_path)
    time.sleep(1)  # nothing may have been forked: the stub sees only should_run's own identity lookups, no change
    new = json.loads((tmp_path / "state.json").read_text())["calls"][calls:]
    assert all(c[:2] in (["agent", "get"], ["pane", "get"]) for c in new), new


def _calls(tmp_path):
    return len(json.loads((tmp_path / "state.json").read_text())["calls"])


def test_a_hook_from_outside_a_herdr_pane_leaves_the_team_alone(tmp_path):
    run_team(tmp_path)
    calls = _calls(tmp_path)
    proc = subprocess.run(["bash", str(TEAM_SH), "--background"], env=_hook_env(tmp_path, "fakeserv"),
                          input='{"source":"startup"}', capture_output=True, text=True, timeout=HANG)
    assert "hook fired (source=startup" in (tmp_path / "cache" / "mml-team.log").read_text()
    _assert_left_alone(tmp_path, proc, calls)


def test_an_ancestor_whose_arguments_only_name_the_server_does_not_count(tmp_path):
    # argv: python3 -c CODE bash team.sh --background /x/fakeserv server -- the words are arguments, not the executable
    run_team(tmp_path)
    calls = _calls(tmp_path)
    code = "import subprocess, sys; sys.exit(subprocess.run(sys.argv[1:4]).returncode)"
    proc = subprocess.run([sys.executable, "-c", code, "bash", str(TEAM_SH), "--background", "/x/fakeserv", "server"],
                          env=_hook_env(tmp_path, "fakeserv"), input='{"source":"startup"}',
                          capture_output=True, text=True, timeout=HANG)
    _assert_left_alone(tmp_path, proc, calls)


def test_a_hook_below_the_server_process_runs_team_sh(tmp_path):
    # a stand-in server: bash linked as `fakeserv`, run as `fakeserv server`, where `server` is a script in its cwd that
    # starts the hook as a child, so the hook's ancestry has argv [.../fakeserv, server]
    run_team(tmp_path)
    srv = tmp_path / "srv"
    srv.mkdir()
    (srv / "fakeserv").symlink_to(shutil.which("bash"))
    (srv / "server").write_text(f'bash "{TEAM_SH}" --background\n')
    proc = subprocess.run([str(srv / "fakeserv"), "server"], cwd=srv, env=_hook_env(tmp_path, "fakeserv"),
                          input='{"source":"startup"}', capture_output=True, text=True, timeout=HANG)
    assert proc.returncode == 0, proc.stderr
    deadline = time.time() + HANG
    # past the hook gate: the team run_team built (mml-coder and mml-reviewer, the only roles in the run) is intact, so
    # team.sh logs "team intact" and stops (m7-teamintact1); a broken team would log "team setup starting" instead
    ran = ("team intact", "team setup starting")
    while time.time() < deadline and not any(r in _hook_log_tail(tmp_path) for r in ran):
        time.sleep(0.2)
    tail = _hook_log_tail(tmp_path)
    assert "outside a Herdr pane" not in tail and "team intact" in tail


# m7-teamintact1: the intact check reads the enable switches first, so a role left out of the run (the user closed
# mml-reviewer3 and mml-reviewer4 on 2026-11-26 and set MML_REVIEWER3=0 / MML_REVIEWER4=0) never forces a rebuild.
def _assert_intact_not_rebuilt(proc, st):
    assert proc.returncode == 0, proc.stderr
    assert "team intact" in proc.stderr
    assert "closing existing" not in proc.stderr and "starting mml-" not in proc.stderr
    assert not starts(st) and not [c for c in st["calls"] if c[:2] == ["pane", "close"]]


@pytest.mark.parametrize("unrecorded", [(), ("mml-reviewer3", "mml-reviewer4")], ids=["records-kept", "records-gone"])
def test_two_disabled_reviewers_whose_panes_are_gone_leave_the_team_intact(tmp_path, unrecorded):
    proc, st = _intact_team(tmp_path, all_enabled=True, gone=("mml-reviewer3", "mml-reviewer4"), unrecorded=unrecorded,
                            env={"MML_REVIEWER3": "0", "MML_REVIEWER4": "0"})
    assert "mml-reviewer3 disabled (MML_REVIEWER3=0)" in proc.stderr
    assert "mml-reviewer4 disabled (MML_REVIEWER4=0)" in proc.stderr
    _assert_intact_not_rebuilt(proc, st)


def test_an_enabled_reviewers_missing_pane_is_not_intact(tmp_path):
    # only reviewer4 is switched off: reviewer3 is part of the run, so its gone pane forces the rebuild
    proc, st = _intact_team(tmp_path, all_enabled=True, gone=("mml-reviewer3", "mml-reviewer4"),
                            env={"MML_REVIEWER4": "0"})
    assert proc.returncode == 0, proc.stderr
    assert "team intact" not in proc.stderr
    assert "closing existing" not in proc.stderr and not closes(st)  # m7-teamheal1: only the missing role is rebuilt
    started = [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]]
    assert started == ["mml-reviewer3"]  # the heal never creates a disabled role, nor restarts a live one


def test_all_twelve_roles_enabled_and_live_are_intact(tmp_path):
    proc, st = _intact_team(tmp_path, all_enabled=True)
    for name in ALL_ROLES[1:6]:
        assert f"{name} will work in" in proc.stderr  # each extra coder's worktree check passed: all twelve are in the run
    assert "disabled (" not in proc.stderr
    _assert_intact_not_rebuilt(proc, st)


# ---- m7-teamheal1: heal a partly broken team, never close a live worker ---------------------------------------------------
# 2026-12-02 15:46: one nameless pane (mml-coder4's) made the old all-or-nothing check close and recreate every worker.

def _changes(st):
    """Every call that changes something (the raw log), as (verb pair, target or name)."""
    return [(tuple(c[:2]), c[2] if c[:2] != ["pane", "split"] else opt(c, "--pane")) for _, c in raw_writes(st)]


def _state_records(tmp_path):
    return {ln.split()[0]: tuple(ln.split()[1:]) for ln in (tmp_path / "cache" / "mml-team.panes").read_text().splitlines() if ln.strip()}


@pytest.mark.parametrize("missing,partner,direction", [
    ("mml-reviewer5", "w9:p209", "down"),   # lane 5: under its column mate reviewer4
    ("mml-coder6", "w9:p211", "right"),     # lane 6: beside its reviewer
    ("mml-reviewer2", "w9:p201", "down"),   # main grid: under its coder
    ("mml-coder", "w9:p206", "down"),       # main grid: under its reviewer (Herdr splits only right and down)
])
def test_one_missing_role_among_live_ones_is_the_only_one_built(tmp_path, missing, partner, direction):
    # (a) all twelve roles in the run, eleven live in their recorded panes, one gone
    proc, st = _intact_team(tmp_path, all_enabled=True, drop=missing)
    assert proc.returncode == 0, proc.stderr
    assert f"healing the team: rebuilding only {missing};" in proc.stderr
    assert "closing existing" not in proc.stderr and not closes(st)          # no live pane is closed
    splits = [c for c in st["calls"] if c[:2] == ["pane", "split"]]
    assert len(splits) == 1 and opt(splits[0], "--pane") == partner and opt(splits[0], "--direction") == direction
    assert [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]] == [missing]   # only the missing role is started
    briefed = [c[2] for c in st["calls"] if c[:2] == ["agent", "prompt"] and "brief" in c[3]]
    assert briefed == [missing]
    recs = _state_records(tmp_path)
    new_pane = splits and [c for c in st["calls"] if c[:3] == ["agent", "start", missing]][0][4]
    assert recs[missing][0] == new_pane and len(recs) == 12                   # every live role keeps its record
    assert recs["mml-coder4"] == ("w9:p203", "term_203")
    assert_every_write_follows_a_read_of_its_pane(st)


def test_a_whole_missing_lane_gets_a_column_beside_a_live_one(tmp_path):
    proc, st = _intact_team(tmp_path, all_enabled=True, gone=("mml-coder3", "mml-reviewer3"))
    assert proc.returncode == 0, proc.stderr
    assert not closes(st)
    splits = [(opt(c, "--pane"), opt(c, "--direction")) for c in st["calls"] if c[:2] == ["pane", "split"]]
    assert splits[0] == ("w9:p200", "right")                         # coder3: a column of its own, beside the live coder
    new_coder3 = [c for c in st["calls"] if c[:3] == ["agent", "start", "mml-coder3"]][0][4]
    assert splits[1] == (new_coder3, "down")                         # reviewer3 under its new coder
    assert sorted(c[2] for c in st["calls"] if c[:2] == ["agent", "start"]) == ["mml-coder3", "mml-reviewer3"]


def test_a_recorded_pane_whose_agent_lost_its_name_is_renamed_not_closed(tmp_path):
    # (b) the coder4 case: its recorded pane still runs Claude Code (titled "MML Coder 4") but Herdr has no name for it
    proc, st = _intact_team(tmp_path, all_enabled=True, unnamed={"mml-coder4": "MML Coder 4"})
    assert proc.returncode == 0, proc.stderr
    assert "lost its name" in proc.stderr and "renamed back in pane w9:p203" in proc.stderr
    assert "team intact after healing: mml-coder4 (renamed back in pane w9:p203)" in proc.stderr
    assert _changes(st) == [(("agent", "rename"), "w9:p203")]          # the one change: the rename
    assert [c for c in st["raw_calls"] if c[:2] == ["agent", "rename"]] == [["agent", "rename", "w9:p203", "mml-coder4"]]
    assert_every_write_follows_a_read_of_its_pane(st)
    assert _state_records(tmp_path)["mml-coder4"] == ("w9:p203", "term_203")


def test_a_renamed_agent_and_a_missing_role_heal_together(tmp_path):
    proc, st = _intact_team(tmp_path, all_enabled=True, unnamed={"mml-coder4": "Claude Code"}, drop="mml-reviewer6")
    assert proc.returncode == 0, proc.stderr
    assert not closes(st)
    assert [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]] == ["mml-reviewer6"]
    assert ["agent", "rename", "w9:p203", "mml-coder4"] in st["raw_calls"]


def test_a_nameless_agent_with_another_workers_title_is_left_alone(tmp_path):
    proc, st = _intact_team(tmp_path, all_enabled=True, unnamed={"mml-coder4": "MML Coder 3"})
    assert proc.returncode == 0, proc.stderr
    assert "mml-coder4: its recorded pane w9:p203 hosts an agent with no name titled \"MML Coder 3\"" in proc.stderr
    assert not _changes(st)                                            # not renamed, not closed, not rebuilt
    assert "team intact" in proc.stderr and _state_records(tmp_path)["mml-coder4"] == ("w9:p203", "term_203")


def test_a_role_live_in_another_pane_is_kept_and_its_record_updated(tmp_path):
    proc, st = _intact_team(tmp_path, move="mml-reviewer")
    assert proc.returncode == 0, proc.stderr
    assert "team intact after healing: mml-reviewer (record now pane w9:p299)" in proc.stderr
    assert not _changes(st)
    assert _state_records(tmp_path)["mml-reviewer"] == ("w9:p299", "term_299")


def test_an_unusable_agent_list_changes_nothing(tmp_path):
    proc, st = _intact_team(tmp_path, drop="mml-reviewer", list_mode="invalid_json")
    assert proc.returncode != 0 and "which roles are live cannot be told; changing nothing" in proc.stderr
    assert not _changes(st)


def test_a_bare_shell_in_a_recorded_pane_is_an_orphan_and_its_role_rebuilt(tmp_path):
    # the role's agent exited (no agent on its recorded pane): that pane is closed as an orphan, the role rebuilt; live ones stay
    proc, st = _intact_team(tmp_path, drop="mml-reviewer", bare_panes=["w9:p206"])
    assert proc.returncode == 0, proc.stderr
    assert "its recorded pane w9:p206 hosts no agent (a bare shell)" in proc.stderr
    assert closes(st) == ["w9:p206"] and "closing orphaned mml-reviewer pane w9:p206" in proc.stderr
    assert [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]] == ["mml-reviewer"]


# m7-teamheal1fix1 (review m7-teamheal1 r1, P2): a worker whose name comes back after the survey's agent-list snapshot (a
# dispatcher relaunch restoring it; the stub registers the name as `agent get` reads the pane) is live: a heal never closes
# it, adopts it instead of rebuilding it, and records its pane.
def _assert_reviewer_kept(proc, st, tmp_path):
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" not in closes(st) and not closes(st)
    assert any(a["name"] == "mml-reviewer" and a["pane_id"] == "w9:p999" for a in st["agents"])
    assert "mml-reviewer" not in [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]]
    assert _state_records(tmp_path)["mml-reviewer"] == ("w9:p999", "term_999")
    assert "heal: mml-reviewer is live in pane w9:p999" in proc.stderr


def test_a_role_whose_name_returns_on_the_surveys_read_is_kept_not_closed(tmp_path):
    # the reviewer's probe: the survey's own fresh read of the recorded pane finds the role's name
    proc, st = run_team(tmp_path, extra_agents=[("restoring-reviewer", "w9:p999")],
                        orphans=[("mml-reviewer", "w9:p999", "term_999")], name_on_get={"w9:p999": "mml-reviewer"},
                        env_extra={"MML_TEAM_REBUILD": "0"})
    _assert_reviewer_kept(proc, st, tmp_path)
    assert "found by the survey" in proc.stderr


def test_a_role_that_turns_live_before_the_close_pass_is_adopted_not_closed(tmp_path):
    # the survey reads the pane for another role's record (the name lands then) and so misses the reviewer; the close
    # pass's second agent list finds it holding its name: adopted, never closed (the coder's stale record is refused)
    proc, st = run_team(tmp_path, extra_agents=[("restoring-reviewer", "w9:p999")],
                        orphans=[("mml-coder", "w9:p999", "term_999")], name_on_get={"w9:p999": "mml-reviewer"},
                        env_extra={"MML_TEAM_REBUILD": "0"})
    _assert_reviewer_kept(proc, st, tmp_path)
    assert "found by the close pass" in proc.stderr
    assert [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]] == ["mml-coder"]


def test_an_orphan_record_whose_pane_regains_its_role_name_is_adopted_not_closed(tmp_path):
    # the orphan-pass twin: the survey reads only the role's last record (a gone pane), so the older record's pane is
    # first read by the orphan pass, where the name is back: adopted, not closed as an orphan
    proc, st = run_team(tmp_path, extra_agents=[("restoring-reviewer", "w9:p999")],
                        orphans=[("mml-reviewer", "w9:p999", "term_999"), ("mml-reviewer", "w9:p998", "term_998")],
                        name_on_get={"w9:p999": "mml-reviewer"}, env_extra={"MML_TEAM_REBUILD": "0"})
    _assert_reviewer_kept(proc, st, tmp_path)
    assert "found by the orphan pass" in proc.stderr


def test_a_forced_rebuild_still_closes_a_role_whose_name_returns(tmp_path):
    # MML_TEAM_REBUILD=1 (run_team's default) keeps today's close-and-recreate for the same panes
    proc, st = run_team(tmp_path, extra_agents=[("restoring-reviewer", "w9:p999")],
                        orphans=[("mml-reviewer", "w9:p999", "term_999")], name_on_get={"w9:p999": "mml-reviewer"})
    assert proc.returncode == 0, proc.stderr
    assert "w9:p999" in closes(st) and "heal:" not in proc.stderr


def _dialog_text(st):
    return [c for c in st["raw_calls"] if c[:2] == ["pane", "send-keys"]]


@pytest.mark.parametrize("who", ["mml-reviewer", "mml-reviewer2"])
def test_a_codex_start_blocked_by_the_update_dialog_skips_it_with_esc(tmp_path, who):
    # (c) the Codex start answers agent_not_ready; the pane shows the update dialog: Esc, wait for idle, carry on
    proc, st = run_team(tmp_path, reviewer2=True, update_dialog=[who])
    assert proc.returncode == 0, proc.stderr
    keys = _dialog_text(st)
    assert len(keys) == 1 and keys[0][3:] == ["esc"]                    # Esc only: never 1 (Update now) or 3 (Skip until next)
    assert f"{who}: update dialog skipped; ready" in proc.stderr and f"{who} briefed" in proc.stderr
    assert [c[2] for c in st["calls"] if c[:2] == ["agent", "start"]].count(who) == 1   # not started a second time
    assert ["agent", "wait", keys[0][2], "--until", "idle", "--timeout", "60000"] in st["raw_calls"]
    assert_every_write_follows_a_read_of_its_pane(st)


def test_a_codex_coder_blocked_by_the_update_dialog_skips_it_too(tmp_path):
    # the fixture's profile mixed starts mml-coder3 as Codex (codex_coder_line)
    proc, st = run_team(tmp_path, coder3="ok", update_dialog=["mml-coder3"], profiles=PROFILES)
    assert start_lines(st)["coder3"][0] == "codex"
    assert proc.returncode == 0, proc.stderr
    assert "mml-coder3: update dialog skipped; ready" in proc.stderr and "mml-coder3 briefed" in proc.stderr
    assert len(_dialog_text(st)) == 1


@pytest.mark.parametrize("scenario", ["other-blocker", "esc-ignored"])
def test_a_blocked_codex_start_without_the_dialog_or_still_blocked_keeps_the_warn_path(tmp_path, scenario):
    kw = {"dialog_text": "Sign in with ChatGPT"} if scenario == "other-blocker" else {"esc_ignored": True}
    proc, st = run_team(tmp_path, reviewer2=True, update_dialog=["mml-reviewer2"], **kw)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-reviewer2: herdr agent start mml-reviewer2:" in proc.stderr and "agent_not_ready" in proc.stderr
    assert "update dialog skipped" not in proc.stderr
    assert len(_dialog_text(st)) == (0 if scenario == "other-blocker" else 1)

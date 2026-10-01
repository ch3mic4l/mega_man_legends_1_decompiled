"""Tests for tools/team.sh: the reviewer-start retry logic (.team/team-retry-r1-task.md) and the
mml-automater handling / 2x2 layout (.team/teamlayout-r1-task.md).

Runs the real script, in the foreground, against a stateful stub `herdr` on PATH -- never the real
herdr, so no live pane is touched. The stub keeps its state in a JSON file (panes, agents) and can be
told to fail a given call a given number of times via a scenario file:

  * `start_failures`: list of failures for successive `agent start mml-reviewer` calls; each is
    `{"code": ..., "holder": "own"|"other"|None, "stale": bool}`. A failed start with "stale" leaves
    a dead registration for mml-reviewer on the reviewer pane (as a self-updated Codex does).
  * `prompt_failures`: same idea for `agent prompt mml-reviewer` (the /rename step).
  * `brief_failures`: same again for the brief prompt to mml-reviewer; each is `{"code": ...,
    "vanish": bool, "holder": "other"|None, "agent_on_pane": bool}`. "vanish" drops the reviewer's
    registration (a Codex that exited and took its registration with it); "holder" then registers the
    name on another pane; "agent_on_pane" leaves an agent registered on the reviewer pane under another name;
    "swap_terminal" / "pane_gone" make the reviewer pane's terminal differ / the pane disappear.

Layout scenario: `automater` ("same"|"other"|None) puts an mml-automater agent in our tab, in another
tab, or nowhere; `splits` are the stored ratios of the real three-split topology (`split_0_root` down;
`split_1_0` right = top row; `split_2_1` right = bottom row) that the stub's `pane layout` reports. The
stub's `pane resize` validates its arguments and, like herdr, moves only the split enclosing the
targeted pane along the resize axis, by a signed ratio delta (right/down +, left/up -); `resize_fails`
fails it, `resize_noop` makes it succeed without changing anything. `orphans` seeds the
orchestrator's state file; `agent_get_modes` maps a pane to a malformed `agent get` answer.

Cases: a reviewer brief that fails agent_not_found restarts Codex in our pane and re-briefs, but only when the
name is truly unheld; otherwise (or after the attempt bound) it dies. agent_name_taken held by our own pane recovers; held by another pane dies (and never clears
the other pane's name); agent_not_running and unrelated errors behave as before; retries stay bounded.
"""

import json
import os
import subprocess
import textwrap
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
TEAM_SH = REPO / "tools" / "team.sh"

STUB = textwrap.dedent(
    r'''
    #!/usr/bin/env python3
    import json, os, sys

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
        out({"agent": a})
    elif cmd == ["agent", "list"] and st.get("list_mode"):
        if st["list_mode"] == "fail":
            fail("internal_error")
        save()
        print(LIST_MODES[st["list_mode"]].replace("PANE", st["list_pane"]))
        sys.exit(0)
    elif cmd == ["agent", "list"]:
        out({"agents": [a for a in st["agents"] if a["name"]]})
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
        if p not in st["panes"]:
            fail("pane_not_found")
        out({"pane": {"pane_id": p, "terminal_id": st["panes"][p],
                      "tab_id": st["pane_tab"].get(p, "w9:t1")}})
    elif cmd == ["pane", "layout"]:
        panes = [{"pane_id": p, "rect": r} for p, r in st["rects"].items() if p in st["panes"]]
        out({"layout": {"panes": panes, "splits": [dict(s) for s in st["splits"]]}})
    elif cmd == ["pane", "resize"]:
        # exactly: resize --pane <id> --direction left|right|up|down --amount <positive float>
        try:
            flags = dict(zip(args[2::2], args[3::2]))
            assert len(args) == 8 and set(flags) == {"--pane", "--direction", "--amount"}
            pane, direction, amount = flags["--pane"], flags["--direction"], float(flags["--amount"])
            assert direction in ("left", "right", "up", "down") and amount > 0
        except (AssertionError, ValueError):
            fail("invalid_args", " ".join(args))
        if pane not in st["panes"] or pane not in st["rects"]:
            fail("pane_not_found")
        if st["resize_fails"]:
            fail("resize_failed")
        if not st["resize_noop"]:
            sid = ("split_0_root" if direction in ("up", "down")
                   else "split_1_0" if st["rects"][pane]["y"] < 30 else "split_2_1")
            for s_ in st["splits"]:
                if s_["id"] == sid:
                    s_["ratio"] += amount if direction in ("right", "down") else -amount
        out({"type": "ok"})
    elif cmd == ["pane", "close"]:
        st["panes"].pop(args[2], None)
        st["agents"] = [a for a in st["agents"] if a["pane_id"] != args[2]]
        out({"type": "ok"})
    elif cmd == ["pane", "split"] and st["split_returns"] and st["split_returns"][0] is not None:
        pid = st["split_returns"].pop(0)  # scenario: the split "returns" an existing pane
        out({"pane": {"pane_id": pid, "terminal_id": st["panes"][pid]}})
    elif cmd == ["pane", "split"]:
        if st["split_returns"]:
            st["split_returns"].pop(0)
        st["next"] += 1
        pid, tid = "w9:p%d" % st["next"], "term_%d" % st["next"]
        st["panes"][pid] = tid
        target = args[args.index("--pane") + 1]
        r = st["rects"].get(target)
        if r:
            if args[args.index("--direction") + 1] == "right":
                st["rects"][pid] = {"x": r["x"] + 93, "y": r["y"], "width": 92, "height": r["height"]}
            else:
                st["rects"][pid] = {"x": r["x"], "y": r["y"] + 30, "width": r["width"], "height": 30}
        st["pane_tab"][pid] = st["pane_tab"].get(target, "w9:t1")
        out({"pane": {"pane_id": pid, "terminal_id": tid}})
    elif cmd == ["agent", "start"]:
        name = args[2]
        pane = args[args.index("--pane") + 1]
        if name == "mml-reviewer":
            sc = st["start_failures"].pop(0) if st["start_failures"] else None
            if sc:
                if sc.get("stale"):
                    st["agents"] = [a for a in st["agents"] if a["pane_id"] != pane]
                    st["agents"].append({"name": "mml-reviewer", "pane_id": pane,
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
        st["agents"].append({"name": name, "pane_id": pane, "terminal_id": st["panes"][pane]})
        out({"agent": {"name": name}})
    elif cmd == ["agent", "prompt"]:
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
        out({"ok": True})
    else:
        fail("stub_unhandled", " ".join(args))
    '''
).lstrip()


def run_team(tmp_path, start_failures=(), prompt_failures=(), brief_failures=(), other_holder=False, automater=None,
             splits=(0.5, 0.5, 0.5), resize_fails=False, resize_noop=False, orphans=(), own_name="",
             automater_below=True, env_extra=None, split_returns=(), agent_get_modes=None,
             bad_origin=False):
    stub_dir = tmp_path / "bin"
    stub_dir.mkdir()
    stub = stub_dir / "herdr"
    stub.write_text(STUB)
    stub.chmod(0o755)
    state = tmp_path / "state.json"
    agents = [{"name": own_name, "pane_id": "w9:p1", "terminal_id": "term_1"}]
    panes = {"w9:p1": "term_1", "w9:p999": "term_999"}
    pane_tab = {"w9:p1": "w9:t1"}
    rects = {"w9:p1": {"x": 0, "y": 0, "width": 93, "height": 30}}
    if other_holder:
        agents.append({"name": "mml-reviewer", "pane_id": "w9:p999", "terminal_id": "term_999"})
    if automater:
        panes["w9:p50"] = "term_50"
        agents.append({"name": "mml-automater", "pane_id": "w9:p50", "terminal_id": "term_50"})
        pane_tab["w9:p50"] = "w9:t1" if automater == "same" else "w9:t2"
        rects["w9:p50"] = ({"x": 0, "y": 30, "width": 93, "height": 30} if automater_below
                           else {"x": 93, "y": 0, "width": 92, "height": 30})
    if orphans:
        cache = tmp_path / "cache"
        cache.mkdir()
        (cache / "mml-team.panes").write_text("".join(f"{r} {p} {t}\n" for r, p, t in orphans))
    state.write_text(json.dumps({
        "calls": [], "next": 10, "panes": panes, "pane_tab": pane_tab, "rects": rects,
        "agents": agents, "resize_fails": resize_fails, "split_returns": list(split_returns),
        "resize_noop": resize_noop, "agent_get_modes": agent_get_modes or {},
        # the real topology: root splits top/bottom, each row splits left/right; `rect` is the origin
        "splits": [{"id": "split_0_root", "direction": "down", "ratio": splits[0], "rect": {"x": 0, "y": 0}},
                   {"id": "split_1_0", "direction": "right", "ratio": splits[1], "rect": {"x": 0, "y": 0}},
                   {"id": "split_2_1", "direction": "right", "ratio": splits[2],
                    "rect": {"x": 7, "y": 7} if bad_origin else {"x": 0, "y": 30}}],
        "start_failures": list(start_failures), "prompt_failures": list(prompt_failures),
        "brief_failures": list(brief_failures),
    }))
    env = {
        "PATH": f"{stub_dir}:{os.environ['PATH']}",
        "HOME": str(tmp_path),
        "XDG_CACHE_HOME": str(tmp_path / "cache"),
        "HERDR_ENV": "1",
        "HERDR_PANE_ID": "w9:p1",
        "CLAUDE_PROJECT_DIR": str(tmp_path),
        "STUB_STATE": str(state),
    }
    if env_extra:
        env.update(env_extra)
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


def test_automater_in_our_tab_builds_2x2(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.5, 0.5, 0.5))
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = splits_of(st)
    assert opt(coder, "--pane") == "w9:p1" and opt(coder, "--direction") == "right"
    assert opt(coder, "--ratio") == "0.5"
    assert opt(reviewer, "--pane") == "w9:p50" and opt(reviewer, "--direction") == "right"
    assert opt(reviewer, "--ratio") == "0.5"
    assert "w9:p50" not in closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["pane", "resize"]]
    assert any(a["name"] == "mml-automater" and a["pane_id"] == "w9:p50" for a in st["agents"])
    # the automater is never recorded as ours
    state_file = (tmp_path / "cache" / "mml-team.panes").read_text()
    assert "mml-automater" not in state_file and "w9:p50" not in state_file


def test_automater_absent_keeps_3_pane_layout(tmp_path):
    proc, st = run_team(tmp_path)
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = splits_of(st)
    assert opt(coder, "--pane") == "w9:p1" and "--ratio" not in coder
    assert opt(reviewer, "--direction") == "down" and "--ratio" not in reviewer
    assert opt(reviewer, "--pane") != "w9:p1"  # below the coder, not the orchestrator
    assert not [c for c in st["calls"] if c[:2] in (["pane", "layout"], ["pane", "resize"])]


def test_automater_in_other_tab_falls_back(tmp_path):
    proc, st = run_team(tmp_path, automater="other")
    assert proc.returncode == 0, proc.stderr
    coder, reviewer = splits_of(st)
    assert opt(reviewer, "--direction") == "down" and "--ratio" not in reviewer
    assert opt(reviewer, "--pane") != "w9:p50"
    assert "w9:p50" not in closes(st)
    assert "using the 3-pane layout" in proc.stderr


def resizes(st):
    return [c for c in st["calls"] if c[:2] == ["pane", "resize"]]


def final_ratios(st):
    return [s_["ratio"] for s_ in st["splits"]]


# (stored ratios, expected resize pane, direction, amount): the pane sits at the split's origin
@pytest.mark.parametrize("splits,pane,direction,amount", [
    ((0.3, 0.5, 0.5), "w9:p1", "down", 0.2),     # root split: top row too short
    ((0.7, 0.5, 0.5), "w9:p1", "up", 0.2),       # root split: top row too tall
    ((0.5, 0.25, 0.5), "w9:p1", "right", 0.25),  # top row split (orchestrator | coder)
    ((0.5, 0.5, 0.7), "w9:p50", "left", 0.2),    # bottom row split (automater | reviewer)
])
def test_off_ratio_is_resized(tmp_path, splits, pane, direction, amount):
    proc, st = run_team(tmp_path, automater="same", splits=splits)
    assert proc.returncode == 0, proc.stderr
    (resize,) = resizes(st)
    assert opt(resize, "--pane") == pane and opt(resize, "--direction") == direction
    assert float(opt(resize, "--amount")) == pytest.approx(amount)
    assert final_ratios(st) == pytest.approx([0.5, 0.5, 0.5])  # only the targeted split moved
    assert "resizing pane" in proc.stderr and "WARN: layout" not in proc.stderr


def test_several_off_splits_are_each_corrected(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.4, 0.3, 0.65))
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 3
    assert final_ratios(st) == pytest.approx([0.5, 0.5, 0.5])
    assert "WARN: layout" not in proc.stderr


def test_resize_that_changes_nothing_is_bounded_then_warns(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.5, 0.25, 0.5), resize_noop=True)
    assert proc.returncode == 0, proc.stderr
    assert len(resizes(st)) == 3  # LAYOUT_PASSES
    assert "WARN: layout: split ratios are still not 0.5 after 3 passes" in proc.stderr
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


def test_split_with_no_pane_at_its_origin_warns_and_does_not_resize(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.5, 0.5, 0.25), bad_origin=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: split split_2_1 is off 0.5 but no pane sits at its origin" in proc.stderr
    assert not resizes(st)


def test_ratio_within_tolerance_is_left_alone(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.5, 0.505, 0.49))
    assert proc.returncode == 0, proc.stderr
    assert not [c for c in st["calls"] if c[:2] == ["pane", "resize"]]


def test_resize_failure_is_not_fatal(tmp_path):
    proc, st = run_team(tmp_path, automater="same", splits=(0.5, 0.25, 0.5), resize_fails=True)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: layout: herdr pane resize failed" in proc.stderr
    assert len([c for c in st["calls"] if c[:2] == ["pane", "resize"]]) == 1
    assert len(splits_of(st)) == 2 and any(a["name"] == "mml-coder" for a in st["agents"])


def test_automater_not_below_orchestrator_warns_but_places_reviewer_beside_it(tmp_path):
    proc, st = run_team(tmp_path, automater="same", automater_below=False)
    assert proc.returncode == 0, proc.stderr
    assert "WARN: mml-automater is not directly below the orchestrator" in proc.stderr
    _, reviewer = splits_of(st)
    assert opt(reviewer, "--pane") == "w9:p50" and opt(reviewer, "--direction") == "right"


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


@pytest.mark.parametrize("role_name", ["mml-coder", "mml-reviewer", "mml-automater"])
def test_should_run_refuses_from_worker_panes(tmp_path, role_name):
    proc, st = run_team(tmp_path, own_name=role_name)
    assert proc.returncode == 0
    assert not splits_of(st)
    assert not closes(st)
    assert not [c for c in st["calls"] if c[:2] == ["agent", "rename"]]

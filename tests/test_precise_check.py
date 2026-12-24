"""tools/pc/precise_check.py: what it reads from a log and when it refuses to judge (its docstring's last paragraph: one test per
way a run can leave something out). No game, no disc: the logs here are written by the test."""
import json
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import precise_check as pck  # noqa: E402


def line(n, stage=3, events=None, words=None, h="0badf00d", ram=None):
    events = 10 * n if events is None else events
    words = 40 * n if words is None else words
    return f"precise: pass {n} stage {stage} events {events} words {words} hash {h}" + (f" ram {ram}" if ram else "")


def log(passes=40, ram_every=10, **kw):
    return "\n".join(["pc_game: something else"] + [line(n, ram="11223344" if n % ram_every == 0 else None, **kw) for n in range(1, passes + 1)])


GROUPS = "20h=0 24h=10 28h=0 2Ch=30 30h=0 34h=0 38h=0 3Ch=0"
REPORT = f"""precise: stage 3: polygons 30 (all=10, some=5, none=10, no address=5); corners exact=60 of 100 (600 permille); whole-pixel corners by group: {GROUPS}
precise: stage 3 code 2Ch: all=10 some=5 none=10 no address=5
precise: some exact: code 2Ch, corners 1000 (corner 0 first): 5
precise: table: ids=60 frames=7 largest frame=12 largest kept=30 of 131072; overflow=0 no table=0 expired=0; lookups=30
"""


def test_a_trace_is_read_line_by_line():
    rows = pck.trace(log())
    assert len(rows) == 40 and rows[9][5] == "11223344" and rows[0][5] is None
    assert pck.judge_trace(rows, 40) == [] and pck.judge_trace(rows, 42) == []


def test_no_trace_line_fails():
    with pytest.raises(pck.Fail, match="no trace line"):
        pck.trace("pc_game: frames 100 reached\n")


def test_a_broken_trace_line_fails():
    with pytest.raises(pck.Fail, match="does not parse"):
        pck.trace(log() + "\nprecise: pass 41 stage 3 events 1 words 2 hash 0badf0")       # cut short


def test_passes_out_of_order_fail():
    with pytest.raises(pck.Fail, match="not 1, 2, 3"):
        pck.trace(line(1) + "\n" + line(3))


def test_fewer_lines_than_passes_fails():
    assert any("40 trace lines for 100 passes" in p for p in pck.judge_trace(pck.trace(log()), 100))


def test_a_gpu_that_heard_nothing_fails():
    assert any("heard nothing" in p for p in pck.judge_trace(pck.trace(log(events=0, words=0)), 40))


def test_a_trace_without_a_ram_hash_fails():
    assert any("RAM hash" in p for p in pck.judge_trace(pck.trace(log(ram_every=1000)), 40))


def test_equal_traces_compare_equal_and_the_first_differing_pass_is_named():
    a = pck.trace(log())
    assert pck.compare_traces(a, pck.trace(log())) is None
    text = log().replace(line(17), line(17, h="deadbeef"))
    why = pck.compare_traces(a, pck.trace(text))
    assert why.startswith("first differing pass 17 (the words to the GPU)") and "deadbeef" in why
    text = log().replace(line(20, ram="11223344"), line(20, ram="99999999"))
    assert pck.compare_traces(a, pck.trace(text)).startswith("first differing pass 20 (the RAM)")
    text = log().replace(line(5), line(5, stage=4))
    assert pck.compare_traces(a, pck.trace(text)).startswith("first differing pass 5 (the stage)")


def test_twins_of_different_length_differ():
    assert pck.compare_traces(pck.trace(log(40)), pck.trace(log(39))) == "40 trace lines off, 39 on"


def test_the_report_is_read():
    c = pck.counts("noise\n" + REPORT)
    assert c["stages"]["3"]["exact"] == 60 and c["stages"]["3"]["whole"]["2Ch"] == 30 and c["table"]["lookups"] == 30
    assert c["some"] == [("2C", "1000", 5)] and c["codes"] == [("3", "2C", 10, 5, 10, 5)]
    assert pck.judge_counts(c) == []


def test_a_missing_report_fails():
    with pytest.raises(pck.Fail, match="table line is missing"):
        pck.counts(log())


def test_a_stage_line_that_does_not_parse_or_add_up_fails():
    with pytest.raises(pck.Fail, match="does not parse"):
        pck.counts(REPORT.replace("(600 permille)", "(600)"))
    with pytest.raises(pck.Fail, match="does not add up"):
        pck.counts(REPORT.replace("exact=60 of 100", "exact=61 of 100"))


@pytest.mark.parametrize("old, new, word", [
    ("lookups=30", "lookups=0", "no polygon was looked up"),
    ("overflow=0", "overflow=3", "overflowed"),
    ("no table=0", "no table=4", "not allocated"),
    ("of 131072", "of 0", "not allocated"),
    ("expired=0", "expired=2", "after their frame"),
])
def test_a_run_that_looked_at_nothing_or_lost_corners_fails(old, new, word):
    assert any(word in p for p in pck.judge_counts(pck.counts(REPORT.replace(old, new))))


def test_a_report_without_a_stage_fails():
    table = [ln for ln in REPORT.splitlines() if "table:" in ln][0]
    assert any("no polygon was looked up" in p for p in pck.judge_counts(pck.counts(table + "\n")))


def test_a_missing_or_empty_chain_fails(tmp_path):
    with pytest.raises(pck.Fail, match="no RAM hash chain"):
        pck.chain(tmp_path / "absent.json")
    (tmp_path / "empty.json").write_text(json.dumps({"checkpoints": []}))
    with pytest.raises(pck.Fail, match="is empty"):
        pck.chain(tmp_path / "empty.json")
    (tmp_path / "one.json").write_text(json.dumps({"checkpoints": [{"n": 1, "kind": "cd", "frame": 5, "window": 0, "stage": 3, "pages": [1, 2]}]}))
    assert pck.chain(tmp_path / "one.json") == [(1, "cd", 5, 0, 3, (1, 2))]


def test_p1s_table_is_read_from_the_document():
    p1 = pck.p1_sample((ROOT / pck.P1_DOC).read_text())
    assert p1[0] == (8015699, 12602475, "24 28 2C 38") and p1[10] == (None, 0, "no sample") and p1[30][1] == 3851602


def test_a_document_without_the_table_fails():
    with pytest.raises(pck.Fail, match="no section"):
        pck.p1_sample("# nothing\n")
    with pytest.raises(pck.Fail, match="has 2 rows"):
        pck.p1_sample("## First sample\n\n| 0 | 5 | 10 | 2C |\n| 1 | — | 0 | no sample |\n\n## Next\n| 2 | 1 | 2 | 2C |\n")


def test_p5s_table_is_read_from_the_document():
    p5 = pck.p5_sample((ROOT / pck.P1_DOC).read_text())
    assert p5[0] == (11866887, 12602475, {"24h": 0, "28h": 48152, "2Ch": 618816, "38h": 68620})      # its own "after" column
    assert p5[4] == (3567213, 3845533, {"24h": 0, "28h": 0, "2Ch": 278320, "38h": 0})                # "=": as before P5
    assert p5[20][0] == 6729942 and p5[10] == (None, 0, {}) and p5[17] == (None, 0, {})


@pytest.mark.parametrize("old, new, word", [
    ("### Continue sweep after P5", "### Another sweep", "no section `Continue sweep after P5`"),
    ("| 6 | 24589452 | 2042712 | 24588972 |", "| 6 | 24589452 | 2042712 | 24588971 |", "stage 6: 24588971 exact"),
    ("| 6 | 24589452 | 2042712 | 24588972 |", "| 6 | 24589452 | 2042711 | 24588972 |", "stage 6: before P5 2042711"),
    ("| 7 | 3866285 | 3504001 | = |", "| 7 | 3866285 | 3504001 | ? |", "has 30 rows"),
    ("| 10 | 0 | — | — | no sample | — |", "| 10 | 4 | 0 | 4 | 0/0/4/0 | 0/0/0/0 |", "before P5 0 of 4"),
])
def test_a_p5_table_that_cannot_be_trusted_fails(old, new, word):
    text = (ROOT / pck.P1_DOC).read_text()
    assert text.count(old) == 1
    with pytest.raises(pck.Fail) as e:
        pck.p5_sample(text.replace(old, new))
    assert word in str(e.value)


def test_a_stage_row_is_equal_different_or_a_failure():
    c = pck.counts(REPORT)
    groups = {"24h": 10, "28h": 0, "2Ch": 30, "38h": 0}
    assert pck.stage_row(3, (60, 100, groups), c)[0] == "equal"
    verdict, text = pck.stage_row(3, (61, 104, groups), c)
    assert verdict == "DIFFERENT" and "exact -1, corners -4" in text
    verdict, text = pck.stage_row(3, (60, 100, {"24h": 0, "28h": 10, "2Ch": 30, "38h": 0}), c)      # the same sums, another group
    assert verdict == "DIFFERENT" and "P5's whole-pixel corners 28:10 2C:30" in text
    assert pck.stage_row(4, (60, 100, groups), c)[0] == "FAIL"            # P5 has the stage, the run has no line for it
    assert pck.stage_row(4, (None, 0, {}), c)[0] == "equal"
    assert pck.stage_row(3, (None, 0, {}), c)[0] == "DIFFERENT"
    assert pck.stage_row(3, (60, 100, groups), None)[0] == "FAIL"


def test_a_case_is_a_route_and_a_seed():
    assert pck.parse_case("new") == ("new", None) and pck.parse_case("6:2") == (6, 2) and pck.parse_stages("0-2,18") == [0, 1, 2, 18]
    for bad in ("old", "6:x", "99"):
        with pytest.raises(pck.Fail):
            pck.parse_case(bad)


def fake_runs(monkeypatch, tmp_path, texts, frames=40, pictures=("same", "same"), chains=(1, 1), mode="off"):
    """twin_pair on logs the test wrote: game_run is replaced by a writer of `texts` (off, on)."""
    a = SimpleNamespace(out=str(tmp_path), frames=frames, ram_every=10, every=15, frame_list=0, timeout=1, program="x")
    monkeypatch.setattr(pck, "under_out", lambda a, name: tmp_path / name)
    monkeypatch.setattr(pck, "route_args", lambda *k: [])
    calls = []

    def run(a, log_path, frames, args, extra, program=None):
        side = len(calls)
        calls.append(extra)
        Path(log_path).write_text(texts[side])
        ram = Path(extra[extra.index("--ramhash") + 1])
        if chains[side]:
            ram.write_text(json.dumps({"checkpoints": [{"n": 1, "kind": "cd", "frame": 5, "window": 0, "stage": chains[side], "pages": [1]}]}))
        for i, word in enumerate(extra):
            if word == "--dump-at" and pictures[side]:
                Path(extra[i + 2]).write_bytes(pictures[side].encode())
        return f"exited with status 0 (frames {frames} reached)", 1.0, 1.0
    monkeypatch.setattr(pck, "game_run", run)
    problems, report = pck.twin_pair(a, "new", None, mode, {})
    assert [("count" if "count" in c else "off") for c in calls] == ["off", "count"]
    assert all(("--renderer" in c) == (mode != "off") for c in calls)
    return problems, report


END = "\nprecise: trace: passes=40 events=400 words=1600 hash=0badf00d ram=11223344\n"
# what a run with the lookup off and the trace on prints: its table line, every number 0
NOTHING = ("\nprecise: no polygon reached a renderer (the lookup is off)\nprecise: table: ids=0 frames=0 largest frame=0 largest kept=0 of 0; "
           "overflow=0 no table=0 expired=0; lookups=0")
OFF = log() + NOTHING + END


def test_twin_passes_on_equal_runs(monkeypatch, tmp_path):
    problems, report = fake_runs(monkeypatch, tmp_path, (OFF, log() + "\n" + REPORT + END.lstrip("\n")))
    assert problems == [] and "0 differences" in report[0] and "30 polygons looked up" in report[0]


@pytest.mark.parametrize("name, off, on, kw, word", [
    ("a word differs", OFF, log().replace(line(7), line(7, h="deadbeef")) + "\n" + REPORT + END, {}, "first differing pass 7"),
    ("the lookup never looked", OFF, log() + "\n" + REPORT.replace("lookups=30", "lookups=0") + END, {}, "no polygon was looked up"),
    ("no report with the lookup on", OFF, log() + END, {}, "table line is missing"),
    ("off printed counts", log() + "\n" + REPORT + END, log() + "\n" + REPORT + END, {}, "lookup off printed counts"),
    ("off looked something up", OFF.replace("lookups=0", "lookups=1"), log() + "\n" + REPORT + END, {}, "lookup off printed counts"),
    ("off made a table", OFF.replace("of 0;", "of 131072;"), log() + "\n" + REPORT + END, {}, "lookup off printed counts"),
    ("off does not say what it looked up", log() + END, log() + "\n" + REPORT + END, {}, "does not say what it looked up"),
    ("a picture differs", OFF, log() + "\n" + REPORT + END, {"pictures": ("same", "other")}, "is not the one of the run with the lookup off"),
    ("a picture is missing", OFF, log() + "\n" + REPORT + END, {"pictures": ("same", "")}, "no picture"),
    ("the chains differ", OFF, log() + "\n" + REPORT + END, {"chains": (1, 2)}, "RAM hash chains differ"),
    ("a chain is missing", OFF, log() + "\n" + REPORT + END, {"chains": (1, 0)}, "no RAM hash chain"),
    ("the closing line differs", OFF, log() + "\n" + REPORT + END.replace("ram=11223344", "ram=55555555"), {}, "closing lines differ"),
    ("the closing line is missing", log() + NOTHING, log() + "\n" + REPORT, {}, "closing lines differ or are missing"),
    ("the run is short", log(30) + NOTHING + END, log(30) + "\n" + REPORT + END, {}, "30 trace lines for 40 passes"),
    ("the switch's lines differ", log() + "\ngpu_select: x=1" + NOTHING + END, log() + "\ngpu_select: x=2\n" + REPORT + END, {}, "switch's lines differ"),
])
def test_twin_fails(monkeypatch, tmp_path, name, off, on, kw, word):
    problems, _ = fake_runs(monkeypatch, tmp_path, (off, on), **kw)
    assert any(word in p for p in problems), (name, problems)


def test_twin_fails_when_a_run_does_not_reach_its_bound(monkeypatch, tmp_path):
    a = SimpleNamespace(out=str(tmp_path), frames=40, ram_every=10, every=15, frame_list=0, timeout=1, program="x")
    monkeypatch.setattr(pck, "under_out", lambda a, name: tmp_path / name)
    monkeypatch.setattr(pck, "route_args", lambda *k: [])
    monkeypatch.setattr(pck, "game_run", lambda *k, **kw: ("FAIL (no exit within 1 s: hang)", 0.0, 0.0))
    problems, _ = pck.twin_pair(a, "new", None, "off", {})
    assert len(problems) == 2 and all("did not end at its frame bound" in p for p in problems)


def test_a_vulkan_twin_must_have_run_on_vulkan(monkeypatch, tmp_path):
    a = SimpleNamespace(out=str(tmp_path), frames=40, ram_every=10, every=15, frame_list=1, timeout=1, program="x")
    monkeypatch.setattr(pck, "under_out", lambda a, name: tmp_path / name)
    monkeypatch.setattr(pck, "route_args", lambda *k: [])
    texts = iter((OFF, log() + "\n" + REPORT + END))

    def run(a, log_path, frames, args, extra, program=None):
        assert extra[extra.index("--renderer") + 1] == "vulkan" and extra[extra.index("--frame-list") + 1] == "check:1"
        Path(log_path).write_text(next(texts))
        return f"exited with status 0 (frames {frames} reached)", 1.0, 1.0
    monkeypatch.setattr(pck, "game_run", run)
    problems, _ = pck.twin_pair(a, "new", None, "vulkan", {})
    assert any("was not on the vulkan renderer" in p for p in problems) and any("frame lists' check" in p for p in problems)


# ---- the renderer a Vulkan twin ran on (m7-precise20a r1 review, finding 2) ------------------------------------------------
# The lines as the game prints them (the formats of src/pc/features/renderer_opt.c and src/pc/gpu/gpu_select.c, written out
# here by hand: not taken from the checker's own patterns).
DEVICE = "llvmpipe (LLVM 20.1.2, 256 bits)"
STARTED = {"vulkan": f"pc_game: renderer=vulkan ({DEVICE})", "shadow": f"pc_game: renderer=original, shadowed by vulkan ({DEVICE})"}
STOPPED = "pc_game: Vulkan stopped: the device was lost; using the original renderer"
CANNOT = "pc_game: Vulkan cannot start: no Vulkan driver; using the original renderer"


def closing(renderer, fallbacks=0, device=True):
    return f"gpu_select: renderer={renderer}{f' ({DEVICE})' if device else ''} frames=40 commands=900 fallbacks={fallbacks}"


def vulkan_logs(head, tail):
    """The two logs of a twin, the same renderer lines in both: `head` before the trace, `tail` after the report."""
    head = "".join(ln + "\n" for ln in head)
    tail = "".join(ln + "\n" for ln in tail)
    return head + log() + NOTHING + END + tail, head + log() + "\n" + REPORT + END.lstrip("\n") + tail


@pytest.mark.parametrize("mode", ["vulkan", "shadow"])
def test_a_vulkan_twin_that_stayed_on_its_renderer_passes(monkeypatch, tmp_path, mode):
    problems, report = fake_runs(monkeypatch, tmp_path, vulkan_logs([STARTED[mode]], [closing(mode)]), mode=mode)
    assert problems == [] and "0 differences" in report[0], problems


# Every row: the SAME lines in both twins (so nothing differs between them), one thing wrong with the renderer. Each must fail,
# for both runs. The row above is the nearest log that passes.
LOST = [
    ("the review's case: started, then stopped, the same in both", "vulkan", [STARTED["vulkan"], STOPPED], [closing("original", 1, False)],
     "the Vulkan GPU was lost during the run"),
    ("only the stop line (the closing line still claims Vulkan)", "vulkan", [STARTED["vulkan"], STOPPED], [closing("vulkan")],
     "the Vulkan GPU was lost during the run"),
    ("only the closing line's count", "vulkan", [STARTED["vulkan"]], [closing("vulkan", 1)], "the switch counted fallbacks=1"),
    ("only the closing line's renderer", "vulkan", [STARTED["vulkan"]], [closing("original", 0, False)], "ended on renderer=original, not on vulkan"),
    ("shadow, stopped in both", "shadow", [STARTED["shadow"], STOPPED], [closing("original", 1, False)], "the Vulkan GPU was lost during the run"),
    ("Vulkan never started", "vulkan", [CANNOT], [closing("original", 0, False)], "0 startup lines"),
    ("vulkan asked, shadow started", "vulkan", [STARTED["shadow"]], [closing("vulkan")],
     "started as renderer=original, shadowed by vulkan, not as the vulkan renderer"),
    ("shadow asked, vulkan started", "shadow", [STARTED["vulkan"]], [closing("shadow")], "started as renderer=vulkan, not as the shadow renderer"),
    ("vulkan asked, ended as shadow", "vulkan", [STARTED["vulkan"]], [closing("shadow")], "ended on renderer=shadow, not on vulkan"),
    ("shadow asked, ended as vulkan", "shadow", [STARTED["shadow"]], [closing("vulkan")], "ended on renderer=vulkan, not on shadow"),
    ("two startup lines", "vulkan", [STARTED["vulkan"], STARTED["vulkan"]], [closing("vulkan")], "2 startup lines"),
    ("a startup line without its device", "vulkan", ["pc_game: renderer=vulkan"], [closing("vulkan")], "the startup line does not parse"),
    ("no closing line", "vulkan", [STARTED["vulkan"]], [], "0 closing lines"),
    ("two closing lines", "vulkan", [STARTED["vulkan"]], [closing("vulkan"), closing("vulkan")], "2 closing lines"),
    ("a closing line that does not parse", "vulkan", [STARTED["vulkan"]], [closing("vulkan").replace("fallbacks=0", "fallbacks=none")],
     "the closing line does not parse"),
]


@pytest.mark.parametrize("name, mode, head, tail, word", LOST, ids=[row[0] for row in LOST])
def test_a_vulkan_twin_fails_when_both_runs_lost_or_never_had_the_renderer_asked_for(monkeypatch, tmp_path, name, mode, head, tail, word):
    off, on = vulkan_logs(head, tail)
    # the twins' renderer lines are equal: only a judgement of each run by itself can fail here
    assert pck.SWITCH_RE.findall(off) == pck.SWITCH_RE.findall(on) != []
    problems, report = fake_runs(monkeypatch, tmp_path, (off, on), mode=mode)
    for side in ("off", "on"):
        assert any(p.startswith(f"new-{mode} {side}: ") and word in p for p in problems), (name, side, problems)
    assert "PROBLEMS" in report[0] and not any("differ" in p for p in problems), problems


def test_the_renderer_is_judged_only_in_a_vulkan_mode():
    with pytest.raises(pck.Fail):
        pck.judge_renderer("off", [])
    assert pck.judge_renderer("vulkan", [STARTED["vulkan"], closing("vulkan")]) == []
    assert pck.judge_renderer("shadow", [STARTED["shadow"], closing("shadow")]) == []


def test_the_stage_runs_ask_for_a_picture_and_fail_without_their_line(monkeypatch, tmp_path):
    a = SimpleNamespace(out=str(tmp_path), frames=4000, timeout=1, program="x")
    monkeypatch.setattr(pck, "under_out", lambda a, name: tmp_path / name)
    monkeypatch.setattr(pck, "route_args", lambda *k: [])
    seen = []

    def run(a, log_path, frames, args, extra, program=None):
        seen.append(extra)
        Path(log_path).write_text("precise: no polygon reached a renderer\nprecise: table: ids=0 frames=0 largest frame=0 largest kept=0 of 131072; "
                                  "overflow=0 no table=0 expired=0; lookups=0\n")
        return f"exited with status 0 (frames {frames} reached)", 1.0, 1.0
    monkeypatch.setattr(pck, "game_run", run)
    stage, c, why = pck.stage_run(a, 3, {})
    assert "--dump-at" in seen[0] and seen[0][:2] == ["--precise", "count"] and "no polygon was looked up" in why
    monkeypatch.setattr(pck, "game_run", lambda *k, **kw: ("stopped at pc_missing_x", 0.0, 0.0))
    assert "did not end at its frame bound" in pck.stage_run(a, 3, {})[2]

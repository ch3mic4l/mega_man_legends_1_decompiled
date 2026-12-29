"""tools/pc/stage_steps.py: what it reads, what it refuses, what its table may not leave out."""
import errno
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import stage_steps as ss  # noqa: E402

ROW = ("row stage=5 result={result} command=1 site={site} group=20 kind=03 handler={handler} why=0 caller=1 primitives={n} outside={outside} "
       "corners=12 area={area} own=2.50 passes=3 first=70 last=90\n")
STAGE = "stage 5 passes=10 pairs=8 areas=5 moved=40 usable={usable} reused=1 cut first=1 stage=1\n"


def log(rows="", usable=30, tail="heard=900 commands=900 lost=0 banks=0\nend\n", mode="answers"):
    return (f"steps 1 mode={mode}\n" + STAGE.format(usable=usable) + rows + "handler stage=5 group=20 kind=03 handler=8010e418 passes=9\ncaller 1 10 20\n" + tail)


def row(result="jump", site=3, handler="8010e418", n=4, outside=0, area=768):
    return ROW.format(result=result, site=site, handler=handler, n=n, outside=outside, area=area)


def kind(name="0b", limit="none", root=9, parts=50):
    return (f"kind stage=5 group=20 kind={name} limit={limit} parts={parts} root50=1 root95={root} root99=12 rootmost=1024 "
            "part50=0 part95=3 part99=4 partmost=7\n")


def write(folder, name, text):
    folder.mkdir(exist_ok=True)
    doc = {"entry": name, "revision": "r", "dirty": [], **ss.named(ss.read(text), ss.Names())}
    (folder / f"{name}.json").write_text(json.dumps(doc))
    listed(folder)


def listed(folder, ended=0, **others):
    """The list `play` leaves: every route with a file there is done, but for OTHERS."""
    routes = {p.stem: "done" for p in sorted(folder.iterdir()) if p.suffix in (".json", ".npz")}
    ss.write_batch(folder, {**routes, **others}, ended)


@pytest.mark.parametrize("text, why", [
    ("", "not a --steps-log"),
    (log().replace("steps 1", "steps 2"), "not a --steps-log"),
    (log(tail="heard=900 commands=900 lost=0 banks=0\n"), "no end"),
    (log()[:-1], "no end"),
    (log(tail="heard=899 commands=900 lost=0 banks=0\nend\n"), "commands were lost"),
    (log(tail="heard=900 commands=900 lost=1 banks=0\nend\n"), "commands were lost"),
    (log(tail="heard=0 commands=0 lost=0 banks=0\nend\n"), "none came"),
    (log(usable=41), "do not add up"),
    (log().replace("pairs=8", "pairs=9"), "do not add up"),
    (log(row(result="odd")), "unknown result"),
    (log(row().replace("stage=5", "stage=6")), "a row of no stage"),
    (log(row().replace("caller=1", "caller=2")), "no caller"),
    (log("other 5\n"), "unknown line"),
])
def test_a_table_that_is_not_whole_is_refused(text, why):
    with pytest.raises(ss.LogError, match=why):
        ss.read(text)


def test_the_handler_has_the_name_of_its_stage():
    names = ss.Names()
    assert names.handler(5, "8010e418") == "Stg_turn_step"
    assert names.handler(5, "00000000") == ""
    assert names.handler(5, "80100001") == "func_80100001"


def test_every_result_that_steps_is_in_the_table_and_no_other(tmp_path, capsys):
    rows = "".join(row(result=r, handler=f"8010{i:04x}") for i, r in enumerate(ss.RESULTS))
    write(tmp_path / "a", "one", log(rows))
    assert ss.main(["table", str(tmp_path / "a")]) == 0
    out, only_new = capsys.readouterr().out.split("Never seen in two passes")
    for i, result in enumerate(ss.RESULTS):
        assert (f"func_8010{i:04X}" in out) == (result in ss.STEPS), result
        assert (f"func_8010{i:04X}" in only_new) == (result == "fresh"), result
    assert f"{len(ss.STEPS)} things step" in out


def test_what_is_cut_from_the_list_is_said(tmp_path, capsys):
    write(tmp_path / "a", "one", log("".join(row(handler=f"8010{i:04x}", area=i) for i in range(1, 4))))
    assert ss.main(["table", str(tmp_path / "a"), "--objects", "1"]) == 0
    out = capsys.readouterr().out
    assert "3 things step, 1 shown" in out and "func_80100003" in out


def test_what_nobody_sees_is_not_listed(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row(n=4, outside=4, area=0)))
    ss.main(["table", str(tmp_path / "a")])
    assert "0 things step" in capsys.readouterr().out


def test_stages_no_route_reached_are_named(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    ss.main(["table", str(tmp_path / "a")])
    out = capsys.readouterr().out
    assert "not covered: " + ", ".join(str(n) for n in range(31) if n != 5) in out
    assert "| 5 | 0, 2 | 10 | 80.0 % | 40 | 75.00 % | 1 | 1 | jump 4 |" in out


def test_a_kind_without_a_limit_is_listed_with_its_steps(tmp_path, capsys):
    write(tmp_path / "a", "one", log(kind() + kind("0a", "measured")))
    write(tmp_path / "b", "two", log(kind(root=11)))
    ss.main(["table", str(tmp_path / "a"), str(tmp_path / "b")])
    out = capsys.readouterr().out
    assert "| 20/0b | 5 | 100 | 1 / 11 / 12 / 1024 | 0 / 3 / 4 / 7 |" in out and "20/0a" not in out


def test_what_is_new_in_every_pass_is_listed_and_nothing_else(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row("fresh", handler="80100001") + row("fresh", handler="80100002") + row("smooth", handler="80100002")))
    ss.main(["table", str(tmp_path / "a")])
    out = capsys.readouterr().out.split("Never seen in two passes")[1]
    assert "func_80100001" in out and "func_80100002" not in out


def test_why_whole_passes_were_not_blended_is_said(tmp_path, capsys):
    write(tmp_path / "a", "one", log())
    ss.main(["table", str(tmp_path / "a")])
    assert "| 5 | first 1, stage 1 |" in capsys.readouterr().out


def test_routes_are_added_up_and_one_is_not_counted_twice(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "b", "two", log(row()))
    ss.main(["table", str(tmp_path / "a"), str(tmp_path / "b")])
    assert "| 5 | 0, 2 | 20 | 80.0 % | 80 |" in capsys.readouterr().out
    write(tmp_path / "b", "one", log(row()))
    assert ss.main(["table", str(tmp_path / "a"), str(tmp_path / "b")]) == 1
    assert "one is there twice" in capsys.readouterr().out


def started(*args):
    """The tool as a coder starts it."""
    return subprocess.run([sys.executable, str(ROOT / "tools/pc/stage_steps.py"), *map(str, args)], capture_output=True, text=True)


def cli(*args):
    got = started(*args)
    return got.returncode, got.stdout + got.stderr


def missing(folder):
    pass


def empty(folder):
    folder.mkdir()


def half(folder):
    """What `play` leaves when no route of the batch came to its end, and a file of something else."""
    folder.mkdir()
    (folder / "one.steps").write_text(log()[:-4])


def a_file(folder):
    folder.write_text("{}")


@pytest.mark.parametrize("batch, why", [(missing, "No such file or directory"), (empty, "no table there"), (half, "no table there"), (a_file, "Not a directory")])
@pytest.mark.parametrize("place", [0, 1, 2])
def test_every_named_batch_must_have_a_table(tmp_path, batch, why, place):
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "b", "two", log(row()))
    batch(tmp_path / "gone")
    folders = [tmp_path / "a", tmp_path / "b"]
    folders.insert(place, tmp_path / "gone")
    status, out = cli("table", *folders)
    assert status == 1 and f"{tmp_path / 'gone'}: {why}" in out and "| Stage |" not in out
    folders.remove(tmp_path / "gone")
    status, out = cli("table", *folders)
    assert status == 0 and out.startswith("2 routes, ") and "| 5 | 0, 2 | 20 |" in out


def test_all_bad_batches_are_named_at_once_and_same_refuses_them_too(tmp_path):
    write(tmp_path / "a", "one", log(row()))
    empty(tmp_path / "empty")
    status, out = cli("table", tmp_path / "gone", tmp_path / "a", tmp_path / "empty")
    assert status == 1 and str(tmp_path / "gone") in out and str(tmp_path / "empty") in out
    for bad in ("gone", "empty"):
        status, out = cli("same", tmp_path / "a", tmp_path / bad)
        assert status == 1 and str(tmp_path / bad) in out and "the same numbers" not in out


def test_a_batch_that_cannot_be_read_is_refused(tmp_path, monkeypatch, capsys):
    """By the call itself: a job may run as root, whom no file mode stops."""
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "shut", "two", log(row()))
    real = os.scandir, os.listdir

    def shut(call):
        def look(path="."):
            if Path(path) == tmp_path / "shut":
                raise PermissionError(errno.EACCES, "Permission denied", str(path))
            return call(path)
        return look

    monkeypatch.setattr(os, "scandir", shut(real[0]))
    monkeypatch.setattr(os, "listdir", shut(real[1]))
    assert ss.main(["table", str(tmp_path / "a"), str(tmp_path / "shut")]) == 1
    assert f"{tmp_path / 'shut'}: Permission denied" in capsys.readouterr().out


def cells(out, head):
    """The rows of the table whose first line starts with HEAD, by its column names."""
    lines = out[out.index(head):].splitlines()
    names = [c.strip() for c in lines[0].strip("|").split("|")]
    rows = [[c.strip() for c in line.strip("|").split("|")] for line in lines[2:lines.index("") if "" in lines else None]]
    assert all(len(r) == len(names) for r in rows)
    return [dict(zip(names, r)) for r in rows]


def test_a_share_is_a_part_of_one_whole(tmp_path, capsys):
    """One thing that jumps in some passes and lacks a part in others, one with many pieces over each other, one that is cut from the list."""
    rows = (row("jump", handler="80100001", area=3000000) + row("part", handler="80100001", area=3000000) + row(handler="80100002", area=1500000) +
            row(handler="80100003", area=500000))
    write(tmp_path / "a", "one", log(rows))
    ss.main(["table", str(tmp_path / "a"), "--objects", "2"])
    out = capsys.readouterr().out
    assert [(r["Handler"], r["Share of what steps"]) for r in cells(out, "| Stage | Object ")] == [("func_80100001", "75.0 %"), ("func_80100002", "18.8 %")]
    assert "2 shown" in out


def test_the_stage_line_has_no_share_of_two_populations(tmp_path, capsys):
    """Stage 1 of the kept run of area2-barrier (f47cd455f8): more corners drawn than projected. Its log still reads; nothing is made of the two."""
    write(tmp_path / "a", "one", log().replace("areas=5", "areas=5 projected=9812 drawn=16336"))
    assert ss.main(["table", str(tmp_path / "a")]) == 0
    out = capsys.readouterr().out
    line, = (r for r in cells(out, "| Stage | Areas ") if r["Stage"] == "5")
    assert {k: v for k, v in line.items() if "%" in v} == {"Blended": "80.0 %", "With a place before": "75.00 %"}
    assert "166.5" not in out and "rojected" not in out


def test_two_runs_with_other_numbers_differ(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "b", "one", log(row(), mode="pictures"))
    assert ss.main(["same", str(tmp_path / "a"), str(tmp_path / "b")]) == 0
    assert "the same numbers" in capsys.readouterr().out
    for text in (log(row(n=5)), log(row(), usable=29), log(), log(row() + kind())):
        write(tmp_path / "b", "one", text)
        assert ss.main(["same", str(tmp_path / "a"), str(tmp_path / "b")]) == 1
    (tmp_path / "b/one.json").unlink()
    listed(tmp_path / "b")
    write(tmp_path / "b", "two", log(row()))
    assert ss.main(["same", str(tmp_path / "a"), str(tmp_path / "b")]) == 1
    assert "only one side has one" in capsys.readouterr().out


def test_a_route_brings_the_cards_it_starts_from():
    entries = [{"id": "a"}, {"id": "b", "start": "a"}, {"id": "c"}, {"id": "d", "start": "b"}]
    assert [e["id"] for e in ss.closure(entries, ["d"])] == ["a", "b", "d"]
    with pytest.raises(ValueError, match="no route of that name: x"):
        ss.closure(entries, ["x"])


def test_the_default_routes_are_in_the_manifest():
    import release_check
    doc, _ = release_check.load(charged=True)
    assert len(ss.closure(doc["milestones"], ss.COVER)) > len(ss.COVER)


def test_tables_of_two_revisions_are_not_added_up(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "b", "two", log(row()))
    path = tmp_path / "b/two.json"
    path.write_text(path.read_text().replace('"revision": "r"', '"revision": "q"'))
    assert ss.main(["table", str(tmp_path / "a"), str(tmp_path / "b")]) == 1
    assert "different revisions: one r, two q" in capsys.readouterr().out
    assert ss.main(["table", str(tmp_path / "b")]) == 0


def test_a_run_of_no_commit_is_said(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    path = tmp_path / "a/one.json"
    ss.main(["table", str(tmp_path / "a")])
    assert "NOT OF A COMMIT" not in capsys.readouterr().out
    path.write_text(path.read_text().replace('"dirty": []', '"dirty": ["src/x.c"]'))
    ss.main(["table", str(tmp_path / "a")])
    assert "NOT OF A COMMIT: one ran with uncommitted src/x.c" in capsys.readouterr().out


def test_a_table_cut_off_while_it_was_written_is_refused(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    path = tmp_path / "a/one.json"
    path.write_text(path.read_text()[:-20])
    write(tmp_path / "b", "two", log(row()))
    assert ss.main(["table", str(tmp_path / "b"), str(tmp_path / "a")]) == 1
    assert str(path) in capsys.readouterr().out


def records(rows, count=None, end=True):
    """A --steps-parts file of ROWS (dicts of steps.h's fields)."""
    import numpy as np
    out = np.zeros(len(rows) + end, ss.PART)
    for i, r in enumerate(rows):
        for k, v in r.items():
            out[i][k] = v
    if end:
        out[-1]["pass"], out[-1]["handler"] = 0xFFFFFFFF, len(rows) if count is None else count
    return b"MMLPART3" + out.tobytes()


@pytest.mark.parametrize("data", [b"", b"MMLPART3", records([{"pass": 7}], end=False), records([{"pass": 7}], count=2), records([{"pass": 7}])[:-3], records([]),
                                  b"MMLPART9" + records([{"pass": 7}])[8:]])
def test_records_that_are_not_whole_are_refused(tmp_path, data):
    (tmp_path / "one.parts").write_bytes(data)
    with pytest.raises(ss.LogError, match="one.parts"):
        ss.read_parts(tmp_path / "one.parts")


def test_the_record_has_the_layout_of_the_header(tmp_path):
    """The C struct written by hand, field by field (steps.h, PcStepsPart), not through the reader's own table."""
    import struct
    one = struct.pack("<4I8B3i5f4h", 9, 8, 0x8010E418, 7, 5, 2, 0, 0x40, 1, 3, 0, 0, -1, 2, -3, 0.5, 1.5, 2.5, 4.0, 0.25, -5, 6, 700, 8)
    (tmp_path / "one.parts").write_bytes(b"MMLPART3" + one + struct.pack("<4I48x", 0xFFFFFFFF, 0, 1, 0))
    got, = ss.read_parts(tmp_path / "one.parts")
    assert [got[k] for k in ("pass", "generation", "handler", "part", "stage", "area", "verdict", "group", "kind", "site")] == [9, 8, 0x8010E418, 7, 5, 2, 0, 0x40, 1, 3]
    assert list(got["root"]) == [-1, 2, -3] and list(got["offset"]) == [0.5, 1.5, 2.5] and got["reach"] == 4 and got["turn"] == 0.25
    assert list(got["box"]) == [-5, 6, 700, 8]


def play(monkeypatch, tmp_path, logs, status=0, mode="answers", nm=0, parts=None):
    """`play` of the two shortest routes, with the release check's runner standing in: it leaves LOGS (entry: text) and returns STATUS."""
    import release_check
    seen = []

    def run_local(doc, a, made, given):
        made.append(tmp_path)
        for e in doc["milestones"]:
            seen.append(release_check.command(e, a, tmp_path, {}))
            if logs.get(e["id"]) is not None:
                (tmp_path / f"{e['id']}.steps").write_text(logs[e["id"]])
            if parts is not None and e["id"] in parts:
                (tmp_path / f"{e['id']}.parts").write_bytes(parts[e["id"]])
        return status

    def run(command, **_):
        assert command[0] == "nm"
        if nm:
            raise subprocess.CalledProcessError(nm, command)
        return subprocess.CompletedProcess(command, 0, "0000000000001000 T __executable_start\n", "")

    monkeypatch.setattr(release_check, "run_local", run_local)
    monkeypatch.setattr(release_check, "command", lambda e, a, work, cards, **_: ["pc_game", e["id"]])
    monkeypatch.setattr(release_check, "revision", lambda: "r")
    monkeypatch.setattr(release_check, "dirty", lambda: [])
    monkeypatch.setattr(ss.subprocess, "run", run)
    got = ss.main(["play", "--out", str(tmp_path / "out"), "--entries", "area2-barrier", "boss-kattelox", "--mode", mode, *([] if parts is None else ["--parts"])])
    return got, seen


def test_play_with_moments_asks_for_their_pictures_and_keeps_them(monkeypatch, tmp_path):
    moments = tmp_path / "events.json"
    moments.write_text(json.dumps([{"route": "area2-barrier", "pass": 9}]))
    (tmp_path / "area2-barrier.capture").write_bytes(b"pictures")
    seen = []

    def run_local(doc, a, made, given):
        import release_check
        made.append(tmp_path)
        seen.extend(release_check.command(e, a, tmp_path, {}) for e in doc["milestones"])
        return 0

    import release_check
    cards = tmp_path / "cards"
    cards.mkdir()
    for e in release_check.load(charged=True)[0]["milestones"]:
        (cards / f"{e.get('start', 'new_game')}.mcd").write_bytes(bytes(131072))
    monkeypatch.setattr(release_check, "run_local", run_local)
    monkeypatch.setattr(release_check, "command", lambda e, a, work, cards, **_: ["pc_game", e["id"]])
    monkeypatch.setattr(ss, "Names", lambda program: None)
    args = ["play", "--out", str(tmp_path / "out"), "--cards", str(cards), "--capture", str(moments), "--entries"]
    assert ss.main([*args, "area2-barrier", "--mode", "pictures"]) == 0
    assert seen[0][-4:] == ["--between-draw", "--between-capture", "10:11", str(tmp_path / "area2-barrier.capture")] and "graphics.frame_rate=30" in seen[0]
    assert (tmp_path / "out/area2-barrier.capture").read_bytes() == b"pictures"
    assert ss.main([*args, "area2-barrier", "--mode", "answers"]) == 2 and ss.main([*args, "boss-kattelox", "--mode", "pictures"]) == 2


def test_play_asks_for_60_and_the_table_and_writes_one_file_each(monkeypatch, tmp_path):
    got, seen = play(monkeypatch, tmp_path, {"area2-barrier": log(row()), "boss-kattelox": log(row())})
    assert got == 0 and len(seen) == 2
    for command in seen:
        assert command[2:6] == ["--option", "graphics.frame_rate=60", "--option", "graphics.renderer=original"]
        assert command[6:] == ["--steps-log", str(tmp_path / f"{command[1]}.steps")]
    assert sorted(p.name for p in (tmp_path / "out").iterdir()) == ["area2-barrier.json", "boss-kattelox.json", "play.batch"]


@pytest.mark.parametrize("cut", [False, True])
def test_play_gives_the_release_check_its_own_functions_back(monkeypatch, tmp_path, cut):
    """They stayed replaced: the next test in the same process that asked for a route's command got this tool's. CUT: the run is stopped."""
    import release_check
    own, during = (release_check.command, release_check.run_one), []

    def run_local(doc, a, made, given):
        during.append((release_check.command, release_check.run_one))
        if cut:
            raise KeyboardInterrupt
        made.append(tmp_path)
        return 0

    monkeypatch.setattr(release_check, "run_local", run_local)
    monkeypatch.setattr(ss, "Names", lambda program: None)
    argv = ["play", "--out", str(tmp_path / "out"), "--entries", "area2-barrier"]
    if cut:
        with pytest.raises(KeyboardInterrupt):
            ss.main(argv)
    else:
        assert ss.main(argv) == 1       # no table was written
    assert len(during) == 1 and during[0][0] is not own[0] and during[0][1] is not own[1]
    assert release_check.command is own[0] and release_check.run_one is own[1]


@pytest.mark.parametrize("cut", [False, True])
def test_a_route_starts_from_a_given_card_and_its_table_is_there_when_it_ends(monkeypatch, tmp_path, capsys, cut):
    """The release check's own runner; only the program's run (run_one) stands in. CUT: the run is stopped in the second route."""
    import release_check
    cards, out, seen = tmp_path / "cards", tmp_path / "out", {}
    cards.mkdir()
    (cards / "stage00-live-card.mcd").write_bytes(bytes(131072))

    def run_one(e, a, work, given, guard):
        if e["id"] == "area2-barrier" and cut:
            assert (out / "death-continue-title.json").is_file()        # kept before the other one ended
            raise KeyboardInterrupt
        seen[e["id"]] = given.get(e.get("start"))
        (work / f"{e['id']}.steps").write_text(log(row()))
        return {"id": e["id"], "pass": True, "detail": "", "seconds": 0, "log": ""}

    monkeypatch.setattr(release_check, "run_one", run_one)
    monkeypatch.setattr(release_check, "revision", lambda: "r")
    monkeypatch.setattr(release_check, "dirty", lambda: [])
    monkeypatch.setattr(release_check, "data_root", lambda program: tmp_path)
    monkeypatch.setattr(release_check, "keep_in_mjs", lambda results: None)
    monkeypatch.setattr(ss, "Names", lambda program: ss_names)
    ss_names = type("N", (), {"handler": lambda *a: "", "caller": lambda *a: ""})()
    real = release_check.load

    def load(**kw):         # the route with a card first, one at a time
        doc, other = real(**kw)
        doc["milestones"].sort(key=lambda e: e["id"] != "death-continue-title")
        return doc, other

    monkeypatch.setattr(release_check, "load", load)
    argv = ["play", "--out", str(out), "--cards", str(cards), "--jobs", "1", "--entries", "death-continue-title", "area2-barrier"]
    if cut:
        with pytest.raises(KeyboardInterrupt):
            ss.main(argv)
        capsys.readouterr()
        assert ss.main(["table", str(out)]) == 1        # what is left says so itself
        said = capsys.readouterr().out
        assert "the run stopped before its end, 1 of 2 routes done; area2-barrier: not finished" in said and "| Stage |" not in said
        assert ss.main(["table", str(out), "--routes", "death-continue-title"]) == 0
        assert "1 of 2 routes: death-continue-title (left out: area2-barrier: not finished)" in capsys.readouterr().out
        return
    assert ss.main(argv) == 0 and seen == {"death-continue-title": cards / "stage00-live-card.mcd", "area2-barrier": None}
    assert ss.main(["table", str(out)]) == 0 and f"{out}: 2 of 2 routes: area2-barrier death-continue-title" in capsys.readouterr().out
    (cards / "stage00-live-card.mcd").write_bytes(bytes(131071))        # a copy that was cut off
    assert ss.main(argv) == 2 and "no card of stage00-live-card" in capsys.readouterr().err
    (cards / "stage00-live-card.mcd").unlink()
    assert ss.main(argv) == 2 and "no card of stage00-live-card" in capsys.readouterr().err
    assert ss.main([*argv, "no-such-route"]) == 2


@pytest.mark.parametrize("drew,want", [("the card", 0), ("llvmpipe", 1), (None, 1)])
def test_in_a_card_job_each_route_is_told_to_the_card_check(monkeypatch, tmp_path, capsys, drew, want):
    """Without it the job's verdict was: runs on the Vulkan renderer were started and none judged. None: a log that names no device."""
    import gpu_run
    import release_check
    ledger, moments, cards = tmp_path / "ledger", tmp_path / "events.json", tmp_path / "cards"
    cards.mkdir()
    ledger.write_text("")
    moments.write_text(json.dumps([{"route": "area2-barrier", "pass": 9}]))
    lines = f"pc_game: renderer=vulkan ({drew})\ngpu_select: renderer=vulkan ({drew}) frames=9 commands=90 fallbacks=0\n" if drew else "pc_game: done\n"

    def run_one(e, a, work, given, guard):
        (work / f"{e['id']}.log").write_text(lines)
        (work / f"{e['id']}.capture").write_bytes(b"pictures")
        return {"id": e["id"], "pass": True, "detail": "", "seconds": 0, "log": ""}

    monkeypatch.setenv(gpu_run.CARD, "the card")
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    monkeypatch.setattr(release_check, "run_one", run_one)
    monkeypatch.setattr(release_check, "revision", lambda: "r")
    monkeypatch.setattr(release_check, "dirty", lambda: [])
    monkeypatch.setattr(release_check, "data_root", lambda program: tmp_path)
    monkeypatch.setattr(release_check, "keep_in_mjs", lambda results: None)
    monkeypatch.setattr(ss, "Names", lambda program: None)
    argv = ["play", "--out", str(tmp_path / "out"), "--cards", str(cards), "--capture", str(moments), "--mode", "pictures", "--entries", "area2-barrier"]
    assert ss.main(argv) == want
    rows = [json.loads(line) for line in ledger.read_text().splitlines()]
    assert len(rows) == 1 and rows[0]["game"] and bool(rows[0]["problems"]) == bool(want)
    assert ("not on the card" in capsys.readouterr().out) == bool(want)


def test_play_keeps_the_parts_when_asked_and_fails_without_them(monkeypatch, tmp_path, capsys):
    whole, logs = records([{"pass": 7, "root": (1, 2, 3)}]), {"area2-barrier": log(row()), "boss-kattelox": log(row())}
    got, seen = play(monkeypatch, tmp_path, logs, parts={"area2-barrier": whole, "boss-kattelox": whole})
    assert got == 0 and seen[0][-2:] == ["--steps-parts", str(tmp_path / f"{seen[0][1]}.parts")]
    import numpy as np
    assert np.load(tmp_path / "out/boss-kattelox.npz")["parts"]["root"].tolist() == [[1, 2, 3]]
    assert not (tmp_path / "boss-kattelox.parts").exists()
    got, _ = play(monkeypatch, tmp_path, logs, parts={"area2-barrier": whole, "boss-kattelox": whole[:-1]})
    assert got == 1 and "FAIL boss-kattelox: boss-kattelox.parts: not a whole" in capsys.readouterr().out


@pytest.mark.parametrize("text, status, mode, why", [
    (None, 0, "answers", "No such file"),                                   # the program ended before it opened the table
    (log(row())[:-4], 0, "answers", "no end"),                              # ... while it wrote it
    (log(row()), 0, "pictures", "played as answers, not pictures"),         # the renderer fell back
    (log(row()), 1, "answers", None),                                       # the table is whole, the route's own rules failed
])
def test_a_route_that_did_not_come_to_its_end_fails_the_run(monkeypatch, tmp_path, capsys, text, status, mode, why):
    good = log(row(), mode=mode)
    got, _ = play(monkeypatch, tmp_path, {"area2-barrier": good, "boss-kattelox": text}, status, mode)
    out = capsys.readouterr().out
    assert got == 1
    assert (tmp_path / "out/area2-barrier.json").is_file()
    assert ss.main(["table", str(tmp_path / "out")]) == 1       # the folder is not taken for a whole batch later
    later = capsys.readouterr().out
    assert "the run ended with 1, " in later and ("1 of 2 routes done; boss-kattelox: " if why else "0 of 2 routes done") in later
    if why:
        assert "stage-steps: FAIL boss-kattelox: " in out and why in out and "1 of 2 tables" in out
        assert not (tmp_path / "out/boss-kattelox.json").exists()


def test_a_symbol_reader_that_fails_is_no_clean_run(monkeypatch, tmp_path):
    logs = {"area2-barrier": log(row()), "boss-kattelox": log(row())}
    assert play(monkeypatch, tmp_path, logs, nm=1)[0] == 2


@pytest.mark.parametrize("name, is_queue", [
    ("pend", True), ("pc_keys_prim", True), ("Effect_take_sprite_primitive", True), ("Shadow_queue_actor", True), ("on_queued", True),
    ("st05_Stg_hoverer_run", False), ("Stg_spark_write_a", False), ("Stg_append", False),
])
def test_the_queue_itself_is_not_named_as_the_caller(name, is_queue):
    assert bool(ss.QUEUES.fullmatch(name)) == is_queue


# --- choose: a limit from the records -------------------------------------------------------------------------------------------------------

def walk(steps, part=1, generation=1, first=100, what="root", verdict=0, group=0x20, kind=5, gap=(), box=(100, 100, 120, 130)):
    """The records of one part that takes STEPS pass by pass; GAP: passes it is not drawn in."""
    rows = []
    for i, s in enumerate(steps):
        if first + i in gap:
            continue
        rows.append({"pass": first + i, "generation": generation, "part": part, "group": group, "kind": kind, "verdict": verdict, "stage": 3, "box": box,
                     what: s if what == "turn" else (s, 0, 0)})
    return rows


def chosen(tmp_path, *rows):
    import numpy as np
    folder = tmp_path / "steps"
    folder.mkdir(exist_ok=True)
    np.savez(folder / "one.npz", parts=np.frombuffer(records(sum(rows, []))[8:], ss.PART)[:-1])
    listed(folder)
    out = tmp_path / "out.json"
    assert ss.main(["choose", str(folder), "--jobs", "1", "--json", str(out)]) == 0
    return json.loads(out.read_text())


@pytest.mark.parametrize("steps,limit,after", [
    ([0, 10, 10, 10, 0, 50, 0], 10, 50),                # goes on for three passes; 50 came alone
    ([0, 10, 0, 10, 0, 10, 0, 0, 0, 0, 90], 10, 90),    # moved every second pass
    ([0, 10, 0, 0, 0, 10, 0, 0, 0, 10, 0], 0, 10),      # every fourth: three lone steps
    ([0, 10, 10, 0, 0, 0, 0], 0, 10),                   # two in a row are no movement
    ([4, 6, 9, 13, 20, 30, 80, 80], 30, 80),            # speeding up is one movement, 30 to 80 is not
    ([10, 10, 10, -10, -10, 25], 10, 25),               # turning back is not like the step before; nor is 25 behind it
    ([0, 0, 0], 0, None),
])
def test_a_limit_is_the_largest_step_that_goes_on(tmp_path, steps, limit, after):
    got = chosen(tmp_path, walk(steps))
    assert got["rows"] == {"2005": [max(limit, 1), 1, 2]}
    above = got["kinds"]["2005"]["root"]["next"]
    assert (above and above[0]) == after


@pytest.mark.parametrize("name,value,steps", [("IN_A_ROW", 1, [0, 10, 10, 10, 0, 50, 0]), ("CADENCE", 9, [0, 10, 0, 0, 0, 10, 0, 0, 0, 10, 0]),
                                              ("LIKE", 9, [10, 10, 10, 90, 0])])
def test_a_looser_rule_lets_the_jump_in(tmp_path, monkeypatch, name, value, steps):
    strict = chosen(tmp_path, walk(steps))["rows"]["2005"][0]
    monkeypatch.setattr(ss, name, value)
    monkeypatch.setattr("concurrent.futures.ProcessPoolExecutor", Here)
    assert chosen(tmp_path, walk(steps))["rows"]["2005"][0] > strict


class Here:
    """A pool of this process, so that a patched constant counts."""
    def __init__(self, jobs):
        pass

    def __enter__(self):
        return self

    def __exit__(self, *why):
        pass

    def map(self, f, jobs, timeout):
        return map(f, jobs)


def lives(*steps, first=100):
    """Each list of steps is a model of its own, one after the other."""
    rows = []
    for i, one in enumerate(steps):
        rows.append(walk(one, generation=i + 1, first=first + 1000 * i))
    return rows


# a movement that speeds up to 24 and stands again: 20, 21, 23, 24, 22, ... are its steps, none of them often enough to be its own speed
RUN = [0, *(1 + i % 12 for i in range(200)), 14, 17, 20, 24, 20, 0, 0, 0]
JUMP = [0, 0, 0, 21, 0, 0, 0]


@pytest.mark.parametrize("extra,rows,inside", [
    ([], [24, 1, 2], None),
    ([JUMP], [24, 1, 2, 20], (21, 1)),                              # 24 is faster, one of 205 moving models: the two overlap
    ([JUMP, [1, 2, 3, 2] * 300], [24, 1, 2, 20], (21, 1)),                    # however rarely the kind goes that fast
    ([[0, 0, 0, 4, 0, 0, 0]], [24, 1, 2], None),                    # too small to tell
    ([[0, 0, 0, 12, 0, 0, 0]], [24, 1, 2], None),                   # one pace at a speed of its own
    ([[0, 21, 0, 0, 0, 21, 0, 0, 0, 21, 0]], [24, 1, 2], None),     # its gait: the same life takes the same step again and again
    ([[0, 21, 0, 0, 0, 21, 0]], [24, 1, 2, 20], (21, 1)),                     # twice is none
    ([[21, 0, 0, 0]], [24, 1, 2], None),                            # as the model appears: there is no pass before it
])
def test_a_jump_inside_the_movement(tmp_path, capsys, extra, rows, inside):
    got = chosen(tmp_path, *lives(RUN, *extra))
    assert got["rows"] == {"2005": rows}
    if inside is None:
        assert got["inside"] == {}
        return
    jumps, moving, faster = got["inside"]["2005"]
    assert (jumps[0][0], faster) == inside
    out = capsys.readouterr().out
    assert "20/05: a jump inside the movement" in out and "limit from rest 20" in out
    assert got["refused"]["one"]["2005"]["refused"] == len([x for x in extra[0] if x == 21])       # the jumps, and nothing of the run


def test_the_limit_from_rest_is_under_the_smallest_jump_of_all(tmp_path, monkeypatch):
    """Under the lower limit the quarter that nobody looks at is smaller too: the jump of 7 counts only then."""
    run = [0, *(1 + i % 12 for i in range(200)), 14, 17, 20, 25, 30, 36, 30, 0, 0, 0]
    steps = lives(run, JUMP, [0, 0, 0, 7.0, 0, 0, 0], [1, 1, 1] * 300)
    monkeypatch.setattr(ss, "OFTEN", 0.2)       # 7 is then no speed of its own
    assert chosen(tmp_path, *steps)["rows"] == {"2005": [36, 1, 2, 6]}
    got = chosen(tmp_path, *steps)["inside"]["2005"]
    assert [x[0] for x in got[0]] == [7, 21]


@pytest.mark.parametrize("before,step,refused", [(10, 21, 1), (11, 21, 0), (-21, 21, 2), (None, 21, 1), (0, 20, 0)])
def test_a_step_beyond_the_limit_from_rest_must_go_on_from_the_pass_before(tmp_path, before, step, refused):
    """As goes_on() in between.c has it: half of the larger one apart is still like it; a pass it was not drawn in is no step.
    The way back of 21 is refused as well: it is not like the 5 before it."""
    last = [5, before or 0, step] if before != 0 else [0, 0, step]
    path = tmp_path / "steps/one.npz"
    chosen(tmp_path, walk(last, gap=(101,) if before is None else ()))
    assert ss.route_refused((path, {0x2005: [24, 1, 2, 20]}))[1][0x2005]["refused"] == refused


def test_a_jump_that_another_limit_refuses_is_not_inside(tmp_path):
    """The part turns half round in the same pass; and a pass that is not blended shows no jump."""
    jump = walk(JUMP, generation=9, first=5000)
    jump[3]["turn"] = 1.9
    assert chosen(tmp_path, walk(RUN), jump)["rows"] == {"2005": [24, 1, 2]}
    assert chosen(tmp_path, walk(RUN), walk(JUMP, generation=9, first=5000, verdict=13))["rows"] == {"2005": [24, 1, 2]}
    assert chosen(tmp_path, walk(RUN), walk(JUMP, generation=9, first=5000))["rows"] == {"2005": [24, 1, 2, 20]}


def test_turns_are_in_hundredths_and_end_at_a_quarter_round(tmp_path):
    got = chosen(tmp_path, walk([0.2, 0.21, 0.2, 0, 0, 0, 1.9], what="turn"), walk([1.9, 1.9, 1.9], what="turn", kind=6, generation=2))
    assert got["rows"] == {"2005": [1, 1, 21], "2006": [1, 1, 141]}


def test_what_the_limits_refuse(tmp_path):
    """Two parts of one model go 10 with it; one of them turns half round on the way: refused alone."""
    turn = walk([10, 10, 10, 10], part=2)
    turn[2]["turn"] = 2.0
    got = chosen(tmp_path, walk([10, 10, 10, 10]), turn, walk([500], first=300, verdict=3))
    one = got["refused"]["one"]["2005"]
    assert (one["parts"], one["refused"], one["split"]) == (8, 1, 1) and one["seen"] == {"root": [[[10, 100]], []], "offset": [[], []], "turn": [[], [[2, 102]]]}
    assert one["moved"] == {"10": 4}


@pytest.mark.parametrize("box,seen", [((316, 0, 400, 4), True), ((317, 0, 400, 50), False), ((-90, -90, 4, 4), True), ((-90, -90, 90, 3), False),
                                      ((400, 100, 500, 130), False), ((0, 236, 9, 900), True), ((0, 237, 9, 900), False)])
def test_a_moment_to_look_at_has_the_part_on_the_screen(tmp_path, box, seen):
    """The kind's largest step is taken outside BOX's edge or inside it: 24 at pass 203; else the largest in sight counts."""
    got = chosen(tmp_path, walk([10, 10, 10, 10]), walk([22, 23, 23, 24], generation=2, first=200, box=box))
    accepted = got["refused"]["one"]["2005"]["seen"]["root"][0]
    assert got["rows"] == {"2005": [24, 1, 2]} and accepted == ([[24, 203], [10, 100]] if seen else [[10, 100]])


def test_the_moments_kept_lie_apart_and_are_three_at_most():
    import numpy as np
    assert ss.looks(np.array([9, 8, 7, 6, 5, 4]), np.array([100, 101, 129, 130, 70, 200])) == [(9.0, 100), (6.0, 130), (5.0, 70)]


@pytest.mark.parametrize("table,why", [
    ("{0,5,1,2}, {0x2005,10,1,2}", None),
    ("{0,5,1,2}, {0x2005,50,1,2}", "20/05: root limit 50, by the rule 10: lets in a jump of 50 at one:104"),
    ("{0,5,1,2}, {0x2005,9,1,2}", "20/05: root limit 9, by the rule 10"),
    ("{0,5,1,2}, {0x2005,10,1,200}", "20/05: turn limit 200, by the rule 2: lets in a jump of 1.9 at one:104"),
    ("{0x2005,10,1,2}", "00/00: its row [5, 1, 2] is missing"),
    ("{0,5,1,2}, {0x2005,10,1,2}, {0x2006,1,1,2}", "20/06: no route has this kind"),
    ("{0,5,1,2}, {0x2005,10,1,2}, {0x2005,10,1,2}", "in it twice"),
    ("{0,5,1,2}, {0x2005,10,1}", "is not read"),
    ("};", "is not read"),
    ("{0,5,1,2}, {0x2005,10,1,2,9}", "20/05: limit from rest [9], by the rule none"),
])
def test_the_table_in_the_game_must_be_the_rule_s(tmp_path, capsys, table, why):
    source = tmp_path / "between.c"
    source.write_text("    static const unsigned limits[][5] = {\n        " + table + "\n    };\n")
    jump = walk([10, 10, 10, 0, 50, 0])
    jump[4]["turn"] = 1.9
    chosen(tmp_path, jump, walk([5, 5, 5], kind=0, group=0, generation=2))
    capsys.readouterr()
    assert ss.main(["choose", str(tmp_path / "steps"), "--jobs", "1", "--table", str(source)]) == (1 if why else 0)
    out = capsys.readouterr().out
    assert why in out if why else "its 2 rows are these" in out


def measured(folder, *routes):
    """A folder as `play --parts` leaves it when it came to its end."""
    import numpy as np
    folder.mkdir()
    for i, route in enumerate(routes):
        np.savez_compressed(folder / f"{route}.npz", parts=np.frombuffer(records(walk([10 + i] * 4))[8:], ss.PART)[:-1])
    listed(folder)
    return folder


def no_records(folder):
    measured(folder, "two")
    (folder / "two.npz").rename(folder / "two.json")        # played without --parts


def lost(folder):
    measured(folder, "two", "three")
    (folder / "three.npz").unlink()


def stopped(folder):
    measured(folder, "two")
    listed(folder, None, three=None)


def failed(folder):
    measured(folder, "two", "three")
    listed(folder, 1, three="failed: a check")


def no_list(folder):
    measured(folder, "two")
    (folder / "play.batch").unlink()


def bad_list(folder):
    measured(folder, "two")
    (folder / "play.batch").write_text('{"routes": {"two": "do')


def odd_list(folder):
    measured(folder, "two")
    (folder / "play.batch").write_text('{"routes": ["two"], "ended": 0}')


def stranger(folder):
    measured(folder, "two", "three")
    ss.write_batch(folder, {"two": "done"}, 0)


def cut_record(folder):
    measured(folder, "two")
    path = folder / "two.npz"
    path.write_bytes(path.read_bytes()[:-40])


def spoilt_record(folder):
    measured(folder, "two")
    path = folder / "two.npz"
    data = bytearray(path.read_bytes())
    data[len(data) // 2] ^= 0xFF
    path.write_bytes(data)


def void_record(folder):
    measured(folder, "two")
    (folder / "two.npz").write_bytes(b"")


def other_record(folder):
    import numpy as np
    measured(folder, "two")
    np.savez(folder / "two.npz", parts=np.zeros(3))


def no_parts(folder):
    import numpy as np
    measured(folder, "two")
    np.savez(folder / "two.npz", parts=np.zeros(0, ss.PART))


@pytest.mark.parametrize("spoil,why", [
    (missing, "No such file or directory"), (empty, "no record of play --parts there"), (a_file, "Not a directory"), (no_records, "no record of play --parts there"),
    (lost, "no .npz file of three, done by play.batch"), (stopped, "the run stopped before its end, 1 of 2 routes done; three: not finished"),
    (failed, "the run ended with 1, 1 of 2 routes done; three: failed: a check"), (no_list, "no play.batch there"), (bad_list, "/play.batch: "),
    (odd_list, "/play.batch: "), (stranger, "three there, not on the list in play.batch"), (cut_record, "/two.npz: "), (spoilt_record, "/two.npz: "),
    (void_record, "/two.npz: "), (other_record, "/two.npz: not the records of play --parts"), (no_parts, "/two.npz: no part of any model in it"),
])
@pytest.mark.parametrize("place", [0, 1])
@pytest.mark.parametrize("to_json", [False, True])
def test_a_bad_batch_beside_a_good_one_is_named_and_nothing_comes_out(tmp_path, spoil, why, place, to_json):
    """Through the command line, as the jobs call it. The empty one passed without a word: the limits were those of the other folders."""
    folders, out = [measured(tmp_path / "good", "one")], tmp_path / "out.json"
    more = ["--jobs", "1", *(["--json", out] if to_json else [])]
    status, said = cli("choose", *folders, *more)
    assert status == 0 and f"{folders[0]}: 1 of 1 routes: one\n" in said and out.exists() == to_json
    if to_json:
        assert json.loads(out.read_text())["folders"] == {str(folders[0]): ["one"]}
        out.unlink()
    spoil(tmp_path / "bad")
    folders.insert(place, tmp_path / "bad")
    got = started("choose", *folders, *more)
    assert got.returncode == 1 and not out.exists()
    line, = got.stdout.splitlines()     # and no other: no result. stderr is not counted: on the farm Python's process pool complains there
    # at exit about its own temporary folder ("Directory not empty: .../pymp-..."). A crash of the tool leaves stdout empty.
    assert "stage-steps" not in got.stderr.replace("stage_steps", "")
    assert line.startswith(f"stage-steps: FAIL {tmp_path / 'bad'}") and why in line


def test_the_caller_s_own_list_of_routes(tmp_path):
    """The kept folders behind the game's rows are older than play.batch; and a run that was cut off is finished by a second one."""
    old, cut, rest = (measured(tmp_path / n, *r) for n, r in (("old", ["one"]), ("cut", ["two"]), ("rest", ["three"])))
    (old / "play.batch").unlink()
    listed(cut, None, three=None)
    call = ["choose", old, cut, rest, "--jobs", "1", "--routes"]
    status, said = cli(*call, "one", "two", "three")
    assert status == 0 and "3 routes, " in said and f"{old}: 1 routes, no play.batch: one" in said and "two (left out: three: not finished)" in said
    status, said = cli(*call, "one", "two", "three", "four")
    assert status == 1 and said == "stage-steps: FAIL no folder holds four\n"
    status, said = cli(*call, "one", "two")
    assert status == 1 and said == f"stage-steps: FAIL {rest / 'three.npz'}: not one of --routes\n"
    empty(tmp_path / "empty")
    status, said = cli(*call[:2], tmp_path / "empty", "--routes", "one")
    assert status == 1 and said == f"stage-steps: FAIL {tmp_path / 'empty'}: no record of play --parts there\n"
    listed(cut, None, two=None)
    status, said = cli("choose", cut, "--routes", "two")
    assert status == 1 and "none of its 1 routes is done" in said


@pytest.mark.parametrize("what", ["table", "same"])
def test_the_tables_of_a_cut_off_run_are_refused_too(tmp_path, what):
    for name in ("a", "b"):
        write(tmp_path / name, "one" if what == "same" else name, log(row()))
    folders = [tmp_path / "a", tmp_path / "b"]
    assert cli(what, *folders)[0] == 0
    listed(folders[1], None, two=None)
    status, said = cli(what, *folders)
    assert status == 1 and said == f"stage-steps: FAIL {folders[1]}: the run stopped before its end, 1 of 2 routes done; two: not finished\n"
    if what == "same":      # each of the two is held against --routes, not their sum
        write(folders[0], "two", log(row()))
        status, said = cli(what, *folders, "--routes", "one", "two")
        assert status == 1 and said == "stage-steps: FAIL no folder holds two\n"
    write(folders[1], "x", log(row()))
    (folders[1] / "x.json").rename(folders[1] / "y.json")
    (folders[1] / "x.json").unlink(missing_ok=True)
    listed(folders[1])
    status, said = cli(what, *folders)
    assert status == 1 and "y.json: the table of x" in said


def test_a_later_run_into_the_same_folder_does_not_borrow_from_the_first(monkeypatch, tmp_path, capsys):
    """The files of the first run lie there; the second is stopped at once, or fails: they are not its own."""
    import release_check
    logs = {"area2-barrier": log(row()), "boss-kattelox": log(row())}
    assert play(monkeypatch, tmp_path, logs)[0] == 0 and ss.main(["table", str(tmp_path / "out")]) == 0

    def cut(*a):
        raise KeyboardInterrupt

    monkeypatch.setattr(release_check, "run_local", cut)
    with pytest.raises(KeyboardInterrupt):
        ss.main(["play", "--out", str(tmp_path / "out"), "--entries", "area2-barrier", "boss-kattelox"])
    capsys.readouterr()
    assert ss.main(["table", str(tmp_path / "out")]) == 1
    assert "stopped before its end, 0 of 2 routes done" in capsys.readouterr().out


def test_no_routes_and_one_route_twice_are_refused(tmp_path, capsys):
    (tmp_path / "empty").mkdir()
    assert ss.main(["choose", str(tmp_path / "empty")]) == 1
    chosen(tmp_path, walk([1]))
    assert ss.main(["choose", str(tmp_path / "steps"), str(tmp_path / "steps")]) == 1
    assert "one is there twice" in capsys.readouterr().out

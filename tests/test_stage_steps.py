"""tools/pc/stage_steps.py: what it reads, what it refuses, what its table may not leave out."""
import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import stage_steps as ss  # noqa: E402

ROW = ("row stage=5 result={result} command=1 site={site} group=20 kind=03 handler={handler} why=0 caller=1 primitives={n} outside={outside} "
       "corners=12 area={area} own=2.50 passes=3 first=70 last=90\n")
STAGE = "stage 5 passes=10 pairs=8 areas=5 projected=100 drawn=60 moved=40 usable={usable} reused=1 cut first=1 stage=1\n"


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
    assert "| 5 | 0, 2 | 10 | 80.0 % | 40 | 75.00 % | 60.0 % | 1 | 1 | jump 4 |" in out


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
    (tmp_path / "empty").mkdir()
    assert ss.main(["table", str(tmp_path / "empty")]) == 1


def test_two_runs_with_other_numbers_differ(tmp_path, capsys):
    write(tmp_path / "a", "one", log(row()))
    write(tmp_path / "b", "one", log(row(), mode="pictures"))
    assert ss.main(["same", str(tmp_path / "a"), str(tmp_path / "b")]) == 0
    assert "the same numbers" in capsys.readouterr().out
    for text in (log(row(n=5)), log(row(), usable=29), log(), log(row() + kind())):
        write(tmp_path / "b", "one", text)
        assert ss.main(["same", str(tmp_path / "a"), str(tmp_path / "b")]) == 1
    (tmp_path / "b/one.json").unlink()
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


def test_a_table_cut_off_while_it_was_written_is_refused(tmp_path):
    write(tmp_path / "a", "one", log(row()))
    path = tmp_path / "a/one.json"
    path.write_text(path.read_text()[:-20])
    assert ss.main(["table", str(tmp_path / "a")]) == 2


def play(monkeypatch, tmp_path, logs, status=0, mode="answers", nm=0):
    """`play` of the two shortest routes, with the release check's runner standing in: it leaves LOGS (entry: text) and returns STATUS."""
    import release_check
    seen = []

    def run_local(doc, a, made):
        made.append(tmp_path)
        for e in doc["milestones"]:
            seen.append(release_check.command(e, a, tmp_path, {}))
            if logs.get(e["id"]) is not None:
                (tmp_path / f"{e['id']}.steps").write_text(logs[e["id"]])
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
    got = ss.main(["play", "--out", str(tmp_path / "out"), "--entries", "area2-barrier", "boss-kattelox", "--mode", mode])
    return got, seen


def test_play_asks_for_60_and_the_table_and_writes_one_file_each(monkeypatch, tmp_path):
    got, seen = play(monkeypatch, tmp_path, {"area2-barrier": log(row()), "boss-kattelox": log(row())})
    assert got == 0 and len(seen) == 2
    for command in seen:
        assert command[2:6] == ["--option", "graphics.frame_rate=60", "--option", "graphics.renderer=original"]
        assert command[6:] == ["--steps-log", str(tmp_path / f"{command[1]}.steps")]
    assert sorted(p.name for p in (tmp_path / "out").iterdir()) == ["area2-barrier.json", "boss-kattelox.json"]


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

"""No skip prompt in a shop (src/pc/features/skip/skip_scenes.c, pc_skip_shops): the verdicts of tools/pc/skip_shop.py and tools/pc/skip_talks.py on
made-up input, then, with `make pc` and the disc, both shops of the real game with random buttons, the option off against on."""
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from pc import skip_shop  # noqa: E402

QUIET = {"prompts": 0}


def test_a_pass_or_a_prompt_that_differs_is_a_finding():
    a = ["0 9 700 aa", "1 9 700 bb"]
    assert skip_shop.verdict((a, QUIET), (list(a), QUIET)) == ""
    assert "pass 1 differs" in skip_shop.verdict((a, QUIET), ([a[0], "1 9 700 bc"], QUIET))
    assert "1 and 2 passes" in skip_shop.verdict((a[:1], QUIET), (a, QUIET))
    assert "empty" in skip_shop.verdict(([], QUIET), ([], QUIET))
    assert "came up 1 times; no pass differs" in skip_shop.verdict((a, QUIET), (a, {"prompts": 1}))


@pytest.mark.parametrize("name", skip_shop.TRIED)
def test_a_message_never_tried_is_a_finding(name):
    full = dict.fromkeys(skip_shop.TRIED, 1)
    assert skip_shop.untried([full, {**full, name: 0}]) == []
    assert skip_shop.untried([{**full, name: 0}] * 2) == [name]


def test_the_table_and_the_scripts_must_agree():
    pytest.importorskip("yaml")
    from pc import skip_talks

    table = skip_talks.listed(skip_talks.TABLE.read_text())
    assert table == {(0x04, 0x09), (0x10, 0x1D)}
    assert skip_talks.disagreement(set(table), table) == []
    assert "04/09 opens" in skip_talks.disagreement(table, {(0x10, 0x1D)})[0]
    assert "05/50 is in" in skip_talks.disagreement(table, table | {(0x05, 0x50)})[0]
    for broken in ("", "pc_skip_shops[] = {\n};", "pc_skip_shops[] = {\n    {0x04, 0x09},\n    {SHOP, 9},\n};"):
        with pytest.raises(ValueError):
            skip_talks.listed(broken)


@pytest.mark.parametrize("script, why", [("exit 3", "exit 3"), ("true", "exit 0"), ("echo SHOP passes=2; echo row > $SHOP_TRACE", "1 of 2 passes")])
def test_a_run_that_fails_or_stops_early_is_no_result(tmp_path, monkeypatch, script, why):
    (tmp_path / "build/pc").mkdir(parents=True)
    monkeypatch.setattr(skip_shop, "ROOT", tmp_path)
    with pytest.raises(RuntimeError, match=why):
        skip_shop.run(["sh", "-c", script], "04:09", 1, 0, 2, 60)


@pytest.mark.parametrize("fault, said", [(None, "skip-talks: 0 problems"), ("a shop too few", "scene 10/1D opens"), ("a scene too many", "05/50 is in"),
                                         ("no code", "no code"), ("no end", "no end"), ("a text", "text bank of"),
                                         ("a scene that pays", "scene 14/25 opens"), ("a menu text in play", "in play, by st05:"),
                                         ("a menu step in play", "in play, by st05:"), ("another bank", "text bank of ['SUB_KEY', 'SUB_WPN'], not at")])
def test_the_game_s_own_scripts(monkeypatch, capsys, tmp_path, fault, said):
    pytest.importorskip("yaml")
    from pc import skip_talks

    if not (skip_talks.glyph_census.ROOT / "disc/ROCK_NEO.EXE").is_file():
        pytest.skip("make extract first")
    row = "    {0x10, 0x1D},\n"
    if fault in ("a shop too few", "a scene too many"):
        text = skip_talks.TABLE.read_text()
        assert text.count(row) == 1
        table = tmp_path / "skip_scenes.c"
        table.write_text(text.replace(row, "" if fault == "a shop too few" else row + "    {0x05, 0x50},\n"))
        monkeypatch.setattr(skip_talks, "TABLE", table)
    elif fault == "no code":
        monkeypatch.setattr(skip_talks.scene_census, "candidates", lambda *_: [])
    elif fault == "no end":
        real = skip_talks.timeline
        monkeypatch.setattr(skip_talks, "timeline", lambda image, base, address: real(image, base, address, most=1))
    elif fault == "a text":
        real_lengths = skip_talks.glyph_census.dispatch
        monkeypatch.setattr(skip_talks.glyph_census, "dispatch", lambda exe: {k: v for k, v in real_lengths(exe).items() if k != 0x9F})
    elif fault == "a scene that pays":
        unit = skip_talks.scene_census.Unit

        def paying(name):
            u = unit(name)
            if name == "st14":
                root = u.lookup(main.tables[main.symbols["Scene_mode_handlers"]][0x25])
                u.bodies[root] = (*u.bodies[root][:2], u.bodies[root][2] + "Game_zenny_add(-5, 0, 0);", *u.bodies[root][3:])
            return u

        main = unit("main")
        monkeypatch.setattr(skip_talks.scene_census, "Unit", paying)
    elif fault in ("a menu text in play", "a menu step in play"):
        plain = skip_talks.scene_census.Unit

        def loading(name):
            u = plain(name)
            if name == "st05":
                f = min(u.bodies)
                u.bodies[f] = (*u.bodies[f][:2], u.bodies[f][2] + ("Cd_enqueue_6(0xCD);" if "text" in fault else "Start_down_menu_step(0);"), *u.bodies[f][3:])
            return u

        monkeypatch.setattr(skip_talks.scene_census, "Unit", loading)
    elif fault == "another bank":
        monkeypatch.setattr(skip_talks, "MENU_TEXTS", set())
    assert skip_talks.main() == (0 if fault is None else 1)
    assert said in capsys.readouterr().out


def test_the_two_shops(capfd):
    if not (ROOT / "build/pc/pc_game").is_file() or not (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file():
        pytest.skip("make pc and the disc first")
    code = skip_shop.main(["--seeds", "2"])
    out = capfd.readouterr().out
    assert code == 0, out[-3000:]
    assert out.count("skip_shop: PASS") == 4

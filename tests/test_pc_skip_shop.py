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


def test_the_two_shops(capfd):
    if not (ROOT / "build/pc/pc_game").is_file() or not (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file():
        pytest.skip("make pc and the disc first")
    code = skip_shop.main(["--seeds", "2"])
    out = capfd.readouterr().out
    assert code == 0, out[-3000:]
    assert out.count("skip_shop: PASS") == 4

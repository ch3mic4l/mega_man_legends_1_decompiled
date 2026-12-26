"""tools/pc/backdrop_check.py on lines of real runs (title, opening, ending; the last two lines are made up), and each lie it must refuse."""
from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import backdrop_check as bc  # noqa: E402

LINES = """\
backdrop: pass 2411 layer 0 from 130 0 to 130 0 at 130 0 size 640 256 first sprites 88 added 0
backdrop: pass 2412 layer 0 from 130 0 to 129 0 at 129 0 size 640 256 placed sprites 88 added 0
backdrop: pass 2812 layer 0 from -11 0 to -11 0 at -11 0 size 640 256 odd sprites 80 added 0
backdrop: pass 4287 layer 2 from 260 0 to 258 0 at 259 0 size 960 256 placed sprites 88 added 0
backdrop: pass 4288 layer 2 from 258 0 to 256 0 at 257 0 size 960 256 placed sprites 80 added 8
backdrop: pass 5133 layer 0 from 2559 918 to 2558 918 at 2559 918 size 2560 2048 placed sprites 99 added 0
backdrop: pass 5134 layer 0 from 2558 918 to 40 918 at 19 918 size 2560 2048 placed sprites 99 added 9
backdrop: pass 5135 layer 0 from 300 918 to 300 918 at 300 918 size 2560 2048 jump sprites 99 added 0
""".splitlines()
END = "backdrop: placed=5 left=3 (first=1 changed=0 jump=1 far=0 odd=1) tiles-added=17"


def log(change=None, end=END):
    lines = list(LINES)
    for old, new in [change] if change else []:
        assert sum(x.count(old) for x in lines) == 1
        lines = [x.replace(old, new) for x in lines]
    return "\n".join(["pc_game: something else", *lines, *([end] if end else [])]) + "\n"


def test_the_real_lines_pass():
    told = bc.judge(log())
    assert (told["placed"], told["left"], told["added"], told["moved"], told["widest"], told["layers"]) == (5, 3, 17, 5, 42, [0, 2])
    assert bc.judge(log(), 5000)["moved"] == 2


@pytest.mark.parametrize("old, new, says", [
    ("at 257 0", "at 256 0 ", "cannot read"),
    ("at 19 918", "at 40 918", "not in the middle"),
    ("at 19 918", "at 1299 918", "the wrong way round"),
    ("at 19 918", "at 61 918", "not in the middle"),
    ("from 258 0", "from 250 0", "comes from"),
    ("sprites 80 added 8", "sprites 80 added 0", "leave no bare strip"),
    ("sprites 80 added 8", "sprites 88 added 0", "number of sprites"),
    ("from 2559 918 to 2558 918 at 2559 918", "from 2559 918 to 2558 1018 at 2559 918", "not in the middle"),
    ("from 300 918 to 300 918 at 300 918", "from 41 918 to 41 918 at 41 918", "left behind"),
    ("from 300 918 to 300 918 at 300 918", "from 300 918 to 300 918 at 170 918", "not at the game's place"),
    ("from -11 0 to -11 0 at -11 0 size 640 256 odd sprites 80", "from 11 0 to 11 0 at 11 0 size 640 256 odd sprites 88", "inside the layer"),
    ("from 300 918 to 300 918 at 300 918 size 2560 2048 jump sprites 99", "from -9 918 to -9 918 at -9 918 size 2560 2048 jump sprites 90", "outside the layer"),
    ("pass 5134 layer 0", "pass 5133 layer 0", "twice"),
])
def test_a_wrong_line_fails(old, new, says):
    with pytest.raises(ValueError, match=says):
        bc.judge(log((old, new)))


@pytest.mark.parametrize("end, says", [(None, "no closing line"), (END.replace("placed=5", "placed=6"), "closing line says"),
                                       (END.replace("added=17", "added=16"), "closing line says")])
def test_a_lost_line_fails(end, says):
    with pytest.raises(ValueError, match=says):
        bc.judge(log(end=end))


def test_the_command_wants_movement(tmp_path, capsys, monkeypatch):
    path = tmp_path / "log"
    path.write_text(log())
    for want, code in (("5", 0), ("6", 1)):
        monkeypatch.setattr(sys, "argv", ["backdrop_check.py", str(path), "--want-moved", want])
        assert bc.main() == code
    assert "too little seen" in capsys.readouterr().out


def test_the_stretches_of_a_live_run():
    """backdrop_play.py's count of each stretch of the script: what moved, how far to the side (round the wrap) and how far up or down."""
    import backdrop_play as bp
    marks = {0: "mark stand pass=2400", 5: "mark turn pass=5130", 8: "mark look pass=8070"}
    lines = [x for n, line in enumerate([*LINES, "backdrop: pass 8073 layer 0 from 726 878 to 719 837 at 723 858 size 2560 2048 placed sprites 88 added 11"])
             for x in ([marks[n]] if n in marks else []) + [line]]
    assert bp.stretches("\n".join(lines)) == {"stand": [3, 2, 0], "turn": [2, 42, 0], "look": [1, 7, 41]}
    assert bp.stretches("\n".join(LINES)) == {}

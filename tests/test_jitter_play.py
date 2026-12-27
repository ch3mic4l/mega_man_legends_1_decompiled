"""tools/pc/jitter_play.py's count of image rebuilds (m7-jitter20c review, finding 1; m7-reactive20afix1): made-up views, no game."""
import contextlib
import io
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import jitter_play as jp  # noqa: E402

VIEW = "1 2 0 3 0 0 0 0 0 100 200 300 0 0".split()       # stage area scene screen page movie load fade placed x y z yaw pitch
PRINTED = "image-rebuild move=0 presenter=0 from=1 scale=2\nimage-rebuild move=1 presenter=1 from=2 scale=2\n"


def views(steps=(5,)):
    """Twelve passes: the first picture, then nothing changes but the image set at the passes of `steps`, each with its reset."""
    rows, made = [], 2
    for p in range(1, 13):
        made += p in steps
        cut = "1" if p == 1 or p in steps else "0"
        rows.append([str(p), cut, cut, *VIEW, str(made)])
    return rows


def counted(trace):
    with contextlib.redirect_stdout(io.StringIO()):
        return jp.cuts(trace)


def test_one_rebuild_in_the_views_and_one_printed_passes():
    assert jp.rebuilds(counted(views()), PRINTED).startswith("image rebuilds: 1 in the views, the renderer printed ['image-rebuild move=1 presenter=1 ")


def test_a_second_generation_step_with_its_own_reset_is_refused():
    bad = jp.extra_rebuild(views())
    stats = counted(bad)            # the cut check alone accepts it: the fault of the review
    assert stats["recreated"] == 2 and not stats["missed"] and not stats["false"]
    with pytest.raises(ValueError, match="image rebuilds: 2 in the views, 1 printed"):
        jp.rebuilds(stats, PRINTED)
    assert [r[-1] for r in bad] != [r[-1] for r in views()] and bad[4] == views()[4]


@pytest.mark.parametrize("printed, told", [("", "1 in the views, 0 printed"), (PRINTED + PRINTED, "1 in the views, 2 printed"),
                                           (PRINTED.replace("presenter=1", "presenter=0"), "1 in the views, 0 printed")])
def test_the_renderer_s_lines_must_say_the_same(printed, told):
    with pytest.raises(ValueError, match=told):
        jp.rebuilds(counted(views()), printed)


def test_no_rebuild_at_all_is_refused():
    with pytest.raises(ValueError, match="0 in the views, 1 printed"):
        jp.rebuilds(counted(views(steps=())), PRINTED)

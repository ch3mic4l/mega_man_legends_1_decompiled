"""tools/pc/limit_pictures.py: which moments are looked at for a limit, and that the pictures cut out are of that model and that pass."""
import json
import struct
import sys
from pathlib import Path

import pytest

np = pytest.importorskip("numpy")
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import limit_pictures as lp
import stage_steps as ss

SEEN = {"root": ([[30.0, 40], [29.0, 80]], [[90.0, 50]]), "offset": ([[4.0, 41]], []), "turn": ([[0.5, 42]], [[1.2, 60]])}
CHOSEN = {"rows": {"4001": [32, 8, 50], "2005": [9, 1, 2], "2006": [9, 1, 2]},
          "refused": {"a": {"4001": {"seen": SEEN}}, "b": {"4001": {"seen": {**SEEN, "root": ([[31.0, 7]], [[80.0, 90]])}}, "2005": {"seen": {
              "root": ([[9.0, 8]], []), "offset": ([], []), "turn": ([], [])}}, "2006": {"seen": {n: ([], []) for n in lp.MEASURES}}}}}


def test_a_kind_gets_its_largest_accepted_and_its_smallest_refused_moment():
    moments, unseen = lp.events(CHOSEN)
    got = [(m["kind"], m["what"], m["measure"], m["step"], m["route"], m["pass"]) for m in moments]
    assert got == [("2005", "accepted", "root", 9.0, "b", 8), ("4001", "accepted", "root", 31.0, "b", 7), ("4001", "accepted", "root", 30.0, "a", 40),
                   ("4001", "accepted", "root", 29.0, "a", 80), ("4001", "refused", "root", 80.0, "b", 90), ("4001", "refused", "root", 90.0, "a", 50)]
    assert unseen == ["2006"]


def test_the_ranges_grow_and_keep_a_pass_between_them():
    moments = [{"route": "a", "pass": n} for n in (20, 5, 6, 8, 12)]
    assert lp.ranges(moments) == {"a": [(6, 10), (13, 14), (21, 22)]}


def scene(tmp_path, ready=1, box=(100, 100, 120, 130), step=31, light=100):
    """One moment at pass 7: the capture (passes 6 and 7, read two later) and the records."""
    parts = np.zeros(2, ss.PART)
    for row, generation, root, where in ((parts[0], 1, step, box), (parts[1], 2, 5, (0, 0, 10, 10))):
        row["pass"], row["generation"], row["group"], row["kind"], row["root"], row["box"] = 7, generation, 0x40, 1, (0, 0, root), where
    np.savez_compressed(tmp_path / "b.npz", parts=parts)
    size = 320 * 240 * lp.SCALE ** 2
    with open(tmp_path / "b.capture", "wb") as f:
        for n, colour in ((8, 10), (9, 20)):
            f.write(struct.pack("<5I", n, n, lp.SCALE, 5 << 24, ready) + bytes([colour, 0, 0, 255]) * size + (bytes([colour + light, 0, 0, 255]) * size if ready == 1 else b""))
    (tmp_path / "events.json").write_text(json.dumps([{"route": "b", "pass": 7, "kind": "4001", "what": "accepted", "measure": "root", "step": 31.0, "limit": 32}]))
    return lp.main(["sheets", *(str(tmp_path / x) for x in ("events.json", ".", ".", "out"))])


def test_a_row_is_the_pass_before_the_half_way_picture_and_the_pass(tmp_path, monkeypatch):
    drawn = []
    monkeypatch.setattr(lp.scale_play, "write_png", lambda path, w, h, rgb: drawn.append(np.frombuffer(rgb, np.uint8).reshape(h, w, 3)))
    assert scene(tmp_path) == 0
    assert [int(drawn[0][50, 50 + c * (lp.CELL + 2), 0]) for c in range(3)] == [10, 120, 20]
    assert "4001 accepted root 31 of 32, b 7, box (100, 100, 120, 130)" in (tmp_path / "out/index.txt").read_text()


def test_a_dark_moment_gives_way_to_the_next_one_and_is_named(tmp_path, capsys):
    """Passes 7 (dark) and 17 of one route, for the same limit: the best first."""
    parts = np.zeros(2, ss.PART)
    for row, at in zip(parts, (7, 17)):
        row["pass"], row["generation"], row["group"], row["kind"], row["root"], row["box"] = at, 1, 0x40, 1, (0, 0, 31), (100, 100, 120, 130)
    np.savez_compressed(tmp_path / "b.npz", parts=parts)
    size = 320 * 240 * lp.SCALE ** 2
    with open(tmp_path / "b.capture", "wb") as f:
        for n, colour in ((8, 0), (9, 0), (18, 90), (19, 90)):
            f.write(struct.pack("<5I", n, n, lp.SCALE, 5 << 24, 1) + bytes([colour, 0, 0, 255]) * size * 2)
    (tmp_path / "events.json").write_text(json.dumps([{"route": "b", "pass": p, "kind": "4001", "what": "accepted", "measure": "root", "step": 31.0, "limit": 32}
                                                      for p in (7, 17)]))
    assert lp.main(["sheets", *(str(tmp_path / x) for x in ("events.json", ".", ".", "out"))]) == 0
    assert "dark, another moment is looked at: 4001 accepted root 31 of 32, b 7" in capsys.readouterr().out
    assert "b 17, box" in (tmp_path / "out/index.txt").read_text()


@pytest.mark.parametrize("planted, says", [({"ready": 0}, "no picture in between"), ({"step": 12}, "the model is not there"),
                                           ({"light": 0}, "4001 accepted: every picture of it is dark")])
def test_a_moment_without_its_pictures_fails(tmp_path, capsys, planted, says):
    assert scene(tmp_path, **planted) == 1
    assert says in capsys.readouterr().out

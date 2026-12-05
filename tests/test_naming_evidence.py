"""tools/naming_evidence.py stream walks on synthetic images (m7-namepass44fix2 r1; no game bytes).

A failed walk (unknown opcode, a missing end marker, a command cut by the next label) must return failure, never the
end-marker or whole-interval success text, and walk() must count it as a finding.
"""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
pytest.importorskip("elftools")
import naming_evidence as ne  # noqa: E402

BASE = 0x1000
CODE = (0x2000, 0x3000)


class FakeImage:
    """The parts of naming_evidence.Image the walks use: read(), is_code(), is_main_code(), addrs."""

    def __init__(self, data, next_label):
        self.data = bytes(data)
        self.addrs = [BASE, next_label]

    def read(self, addr, n):
        off = addr - BASE
        assert 0 <= off and off + n <= len(self.data), "walk read outside the fixture"
        return self.data[off:off + n]

    def is_code(self, v):
        return CODE[0] <= v < CODE[1]

    def is_main_code(self, v):
        return False


def cam(op, low=0):
    return struct.pack("<I", (op << 24) | low)


def vec(op):
    return cam(op) + b"\0" * 12


def camera_image(body):
    return FakeImage(body, BASE + len(body))


def cue(sel, dur, fn):
    return struct.pack("<BBhI", sel, 0, dur, fn)


# camera stream


def test_camera_real_shape_passes():
    body = cam(0x00, 5) + vec(0x10) + cam(0x20) + vec(0x16) + cam(0x06) + cam(0xFF)
    ok, text = ne.walk_camera(camera_image(body), BASE, BASE + len(body))
    assert ok
    assert "5 command(s) before the 0xFF end marker" in text and "whole backing interval" in text


def test_camera_unknown_opcode_in_last_word_fails():
    body = cam(0x00) + cam(0x20) + cam(0x07)
    ok, text = ne.walk_camera(camera_image(body), BASE, BASE + len(body))
    assert not ok
    assert "FAIL unknown opcode class 0x07" in text
    assert "end marker at" not in text and "whole backing interval" not in text


def test_camera_runs_past_next_label_fails():
    body = cam(0x00) + cam(0x01) + cam(0x02)  # no 0xFF word before the label
    ok, text = ne.walk_camera(camera_image(body), BASE, BASE + len(body))
    assert not ok and "FAIL no 0xFF end marker" in text
    assert "whole backing interval" not in text


def test_camera_truncated_vector_command_fails():
    body = cam(0x00) + cam(0x11) + b"\0" * 4  # a 16-byte command with only 8 bytes left
    ok, text = ne.walk_camera(camera_image(body), BASE, BASE + len(body))
    assert not ok and "truncated by the next label" in text


def test_camera_stop_word_first_fails():
    body = struct.pack("<I", 0xFFFFFFFF)
    ok, _ = ne.walk_camera(camera_image(body), BASE, BASE + len(body))
    assert not ok


# cue rows


def test_cues_real_shape_passes():
    body = cue(1, 30, 0x2000) + cue(2, 60, 0x2010) + cue(0xFF, 0, 0)
    ok, text = ne.walk_cues(camera_image(body), BASE, BASE + len(body))
    assert ok
    assert "3 row(s) incl. the end row" in text and "its duration zero, its handler word zero" in text
    assert "handler words that are st02 code: 2/3" in text and "whole backing interval" in text


def test_cues_missing_end_row_fails():
    body = cue(1, 30, 0x2000) + cue(2, 60, 0x2010)
    ok, text = ne.walk_cues(camera_image(body), BASE, BASE + len(body))
    assert not ok and "FAIL no end row" in text and "whole backing interval" not in text


def test_cues_truncated_tail_fails():
    body = cue(1, 30, 0x2000) + b"\xff\0\0\0"  # the end row cut by the next label
    ok, text = ne.walk_cues(camera_image(body), BASE, BASE + len(body))
    assert not ok and "4 trailing byte(s)" in text


# walk() counts failures


def names_at(name):
    return {name: ("st02", BASE, f"D_{BASE:08X}")}


@pytest.mark.parametrize("name,body,bad", [
    ("St02_start_scene_camera_commands", cam(0x00) + cam(0xFF), 0),
    ("St02_start_scene_camera_commands", cam(0x00) + cam(0x07), 1),
    ("St02_start_scene_cues", cue(1, 5, 0x2000) + cue(0xFF, 0, 0), 0),
    ("St02_start_scene_cues", cue(1, 5, 0x2000), 1),
])
def test_walk_counts_failed_walks(name, body, bad, capsys):
    assert ne.walk(camera_image(body), names_at(name)) == bad
    assert f"walk: {bad} failed walk(s)" in capsys.readouterr().out

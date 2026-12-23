"""The reviewed TSV is a fixed inventory, never refreshed by the test."""
import csv
from pathlib import Path

import pytest

from tools.pc.camera_stores import destinations, inventory


def reviewed():
    with Path("tests/camera_stores.tsv").open(newline="") as stream:
        for site, store, disposition in csv.reader(stream, dialect="excel-tab", quoting=csv.QUOTE_NONE):
            yield site + "\t" + store, disposition


def check(rows):
    expected = []
    for store, disposition in reviewed():
        assert disposition.split()[0] in {
            "derived", "unused", "place", "stage", "blend", "limited", "track",
            "shake", "translate", "script", "snapshot", "integrate", "pan"}
        expected.append(store)
    assert len(expected) == 448
    assert rows == expected


def test_stores():
    rows = list(inventory())
    check(rows)
    print("448 stores, 448 reviewed rows")
    for bad in [rows[:-1], rows[::-1], rows + rows[:1]]:
        with pytest.raises(AssertionError):
            check(bad)


@pytest.mark.parametrize("stmt", [
    "Camera_work.heading = 0;", "D_800A396C[0] += 1;", "Camera_motion_angle_x++;",
    "CameraWork *view = &Camera_work;\n    {\n    }\n    view->home.w[2] = 7;",
    "u8 *p = Camera_eye_object;\n    *(s32 *)(p + 0x14) = 2;",
    "PS1_RAM_REF(s32, Camera_yaw[0]) = 3;", "Camera_work = saved;",
    "memcpy(Camera_follow_position, pos, 16);", "Memory_range_zero(&Camera_work, end);",
    "CAMW4(0xC) = 6;", "OW(0x40) += 10;", "CAM_FOLLOW_TARGET();", "CAM_FOLLOW_PLAYER();",
    "LOAD_VEC(0x10, 0x14, 0x18);"])
def test_unlisted_store(tmp_path, stmt):
    for name in ("main", "ovl"):
        (tmp_path / name).mkdir()
        (tmp_path / name / "a.c").write_text("/* Camera_work.heading = 5; */\n")
    assert not list(inventory(tmp_path))
    path = tmp_path / "ovl/a.c"
    path.write_text("void f(void) {\n    " + stmt + "\n}\n")
    extra = list(inventory(tmp_path))
    assert len(extra) == (3 if stmt.startswith(("CAM_FOLLOW", "LOAD_VEC")) else 1)
    rows = [store for store, _ in reviewed()]
    with pytest.raises(AssertionError):
        check(rows + extra)
    print("refused unlisted", extra)


def test_incomplete_source(tmp_path):
    with pytest.raises(ValueError, match="missing main"):
        list(inventory(tmp_path))
    (tmp_path / "main").mkdir()
    (tmp_path / "main/a.c").write_text("Camera_work.pitch == 1;")
    with pytest.raises(ValueError, match="missing ovl"):
        list(inventory(tmp_path))
    with pytest.raises(ValueError, match="unknown vector"):
        list(destinations("LOAD_VEC(1, 2);"))

"""The reviewed TSV is a fixed inventory, never refreshed by the test."""
import csv
import re
from pathlib import Path

import pytest

from tools.pc.camera_stores import destinations, functions, inventory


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
    assert len(expected) == 451
    assert rows == expected


def test_stores():
    rows = list(inventory())
    check(rows)
    print("451 stores, 451 reviewed rows")
    for bad in [rows[:-1], rows[::-1], rows + rows[:1]]:
        with pytest.raises(AssertionError):
            check(bad)


@pytest.mark.parametrize("stmt", [
    "Motion *eye = (Motion *)Camera_eye_object;\n    eye->f18 = 4;",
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


def address_symbols():
    symbols = {}
    for name, value in re.findall(r"^(\w+)\s*=\s*(0x\w+);",
                                  Path("config/symbols.us.main.txt").read_text(), re.M):
        address = int(value, 16)
        if 0x800A3958 <= address < 0x800A3A3C or 0x800BC730 <= address < 0x800BC7F0:
            symbols[name] = address
    assert symbols["Camera_work"] == 0x800A3958 and symbols["Camera_eye_object"] == 0x800BC730
    return symbols


def address_writes(source, symbols):
    """Start at linker addresses, including unnamed D_ labels and pointer rebindings."""
    source = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n"*m[0].count("\n"), source, flags=re.S)
    names = symbols.copy()
    for label in set(re.findall(r"\bD_([0-9A-F]{8})\b", source)):
        addr = int(label, 16)
        if 0x800A3958 <= addr < 0x800A3A3C or 0x800BC730 <= addr < 0x800BC7F0:
            names["D_"+label] = addr
    aliases = {}
    pending = ""
    for num, line in enumerate(source.splitlines(), 1):
        if line == "}":
            aliases.clear()
            pending = ""
        if line.lstrip().startswith("#") or line.endswith("\\"):
            continue
        line = pending + line
        pending = ""
        if re.fullmatch(r"\s*(?:(?:\w+\s+)+\*\s*)?\w+\s*=\s*", line):
            pending = line
            continue
        for part in line.split(";"):
            stmt = part.strip()
            bind = re.fullmatch(r"(?:(?:\w+\s+)+\*\s*)?(\w+)\s*=\s*(.+)", stmt)
            if bind and bind[1] not in names and ("*" in stmt.partition("=")[0] or
                    re.fullmatch(r"(?:\([^()]*\*\)\s*)?&?\w+(?:\[\w+\]|\s*\+\s*\w+)?", bind[2])
                    or bind[2].startswith("PS1_P(")):
                refs = [v for k in re.findall(r"\w+", bind[2]) if (v := aliases.get(k, names.get(k)))]
                if refs:
                    aliases[bind[1]] = refs[0]
                    continue
            copy = re.match(r"(?:mem\w+|bzero|Memory_range_zero)\(([^,]+),", stmt)
            op = re.search(r"(?<![=!<>])=(?!=)|[<>]{2}=|\+\+|--", stmt)
            if not copy and not op:
                continue
            dst = copy[1] if copy else stmt[:op.start()] or stmt[op.end():]
            for word in re.findall(r"\w+", dst):
                addr = aliases.get(word, names.get(word))
                if not addr:
                    continue
                if 0x800A3958 <= addr < 0x800A3964:
                    if word != "Camera_work" and word not in aliases:
                        continue
                    if re.search(r"(?:\.|->)(mode|state|follow_state|lock|transition|ticks|f00|f03|f04|f18|homeLift|probe[XYZ]|blendWeight)\b", dst):
                        continue
                if addr == 0x800A3970 or (addr == 0x800BC730 and "+ 0xC0)" in dst):
                    continue
                yield num, stmt
                break


def check_addresses(paths, table):
    symbols = address_symbols()
    missing = []
    for name, source in paths:
        names = functions(source)
        for line, stmt in address_writes(source, symbols):
            key = f"{name}:{names.get(line)}\t{stmt}"
            if key not in table:
                missing.append(key)
    assert not missing, missing


def test_address_coverage():
    table = {key for key, _ in reviewed()}
    paths = [p for folder in ("src/main", "src/ovl") for p in Path(folder).rglob("*.c")]
    assert paths
    check_addresses(((p.relative_to("src"), p.read_text()) for p in paths), table)
    for src in ["Motion *m = (Motion *)Camera_eye_object;\nm->f18 = 7;",
                "u8 *m;\nm = &Camera_eye_object[0x18];\n*m = 9;",
                "Motion *m =\n (Motion *)Camera_eye_object;\n++m->f18;",
                "Motion *m;\nm = PS1_P(Motion, PS1_A(Camera_eye_object));\nm->f18 -= 2;",
                "Motion *m;\nm = (Motion *)Camera_eye_object;\nm->f18 = 8;",
                "u8 *p = D_800BC748;\n*p = 1;"]:
        with pytest.raises(AssertionError) as error:
            check_addresses([("plant.c", src)], table)
        print(error.value)
    controls = "Camera_work.f18 = 1;\nCameraWork *w = &Camera_work;\nw->f18 = 2;"
    assert not list(destinations(controls))
    check_addresses([("control.c", controls)], table)


def test_store_locations(monkeypatch):
    path = Path("src/main/camera.c")
    original = path.read_text()
    read = Path.read_text
    monkeypatch.setattr(Path, "read_text", lambda p: changed if p == path else read(p))
    # Avoid rescanning every overlay once per planted fault.
    expected = [key for key, _ in reviewed() if key.startswith("main/camera.c:")]
    assert expected

    def camera_rows():
        source = path.read_text()
        names = functions(source)
        return [f"main/camera.c:{names[n]}\t{stmt}" for n, stmt in destinations(source)]

    # Keep macros and comments intact. Move all reviewed stores together.
    changed = "/* shifted */\n" + original
    assert camera_rows() == expected
    stmt = "Camera_work = Camera_saved_work;"
    for mutation in ["Camera_work = Camera_work;", stmt+"\n    "+stmt, ""]:
        changed = original.replace(stmt, mutation, 1)
        with pytest.raises(AssertionError):
            assert camera_rows() == expected
        print("refused store", repr(mutation))
    changed = original.replace("void Camera_run_queued_command(void) {", "void other(void) {")
    with pytest.raises(AssertionError):
        assert camera_rows() == expected
    print("refused wrong function")

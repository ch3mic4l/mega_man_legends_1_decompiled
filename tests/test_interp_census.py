"""Independent N7 fixtures. Each field below has one deliberate corruption."""
import pytest

from tools.pc.interp_census import pairs, trace

ROW = "N7 1 3 0 1 1 -5 2 3 4095 0 1 5 0 0 0 0 0"
NEXT = "N7 2 3 0 1 1 -2 6 3 1 -1 1 5 0 0 0 0 -2000"


def test_labels_are_independent_of_speed():
    assert list(pairs(trace(ROW+"\n"+NEXT, 2))) == [(2, "", (25, 2, 1))]
    for mask in (1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192,
                 16384, 32768, 65536, 131072, 262144, 524288, 1048576, 2097152, *(1 << i for i in range(22, 48)), 3):
        placed = ROW.replace("N7 1", "N7 2")[:-3]+f"{mask} 0"
        assert list(pairs(trace(ROW+"\n"+placed, 2))) == [(2, str(mask), (0, 0, 0))]
    for change in ("2 4 0", "2 3 1"):
        assert list(pairs(trace(ROW+"\n"+NEXT.replace("2 3 0", change), 2))) == [(2, "map", (25, 2, 1))]
    for views in (0, 2):
        bad = NEXT.replace("1 1 -2", f"1 {views} -2")
        assert not list(pairs(trace(ROW+"\n"+bad, 2)))


@pytest.mark.parametrize("index,value", list(enumerate(
    ["N7x", "2", "256", "-1", "2", "-1", "2147483648", "-2147483649", "1.0", "32768", "-32769", "256", "10", "32768", "-32769", "32768", "281474976710656", "32768"])))
def test_corrupt_field(index, value):
    fields = ROW.split()
    fields[index] = value
    with pytest.raises(ValueError) as error:
        trace(" ".join(fields), 1)
    print(index, error.value)


@pytest.mark.parametrize("text", ["", ROW, NEXT, NEXT+"\n"+ROW, ROW+"\n"+ROW,
                                ROW+"\n"+NEXT[:-6], ROW+"\n"+NEXT+" 0", ROW+"\n"+NEXT+"\n"+NEXT])
def test_incomplete_or_reordered(text):
    with pytest.raises(ValueError) as error:
        trace(text, 2)
    print(error.value)


def test_site_moved():
    from tools.pc.interp_census import Observer

    stmt = "case 3:"
    lines = ["void other(void) {\n", stmt+"\n", "}\n", "void f(void) {\n",
             "/*\n", stmt+"\n", "*/\n", "    case 3:\n", "}\n"]
    Observer(lines).insert("f", stmt, "mark();")
    assert lines[7] == "    case 3:\nmark();\n"
    for fn, text in [("missing", stmt), ("f", "case 4:"), ("f", "case")]:
        with pytest.raises(ValueError, match="found 0") as error:
            Observer(lines).insert(fn, text, "mark();")
        print(error.value)


def test_all_placements():
    from pathlib import Path
    from tools.pc.interp_census import Observer, PLACEMENTS

    assert sorted(PLACEMENTS) == [*range(36), 41, 42, 43]
    for bit, (name, fn, statement) in PLACEMENTS.items():
        lines = (Path("src") / name).read_text().splitlines(True)
        Observer(lines).insert(fn, statement, "mark();")
        i, = [i for i, line in enumerate(lines) if line.endswith("\nmark();\n")]
        # Three entry hooks must follow local declarations for the PS1 compiler.
        declarations = {
            0: ["CameraWork *cam = &Camera_work;", "s32 x, y, z;", "s32 i;", ""],
            2: ["CameraWork *camera = &Camera_work;", "s32 cur, yaw;", ""],
            3: ["CameraWork *camera = &Camera_work;", "s32 current, goal;"],
        }.get(bit, [])
        assert [line.strip() for line in lines[i+1:i+2+len(declarations)]] == [
            *declarations, f"PC_HOOK(interp_event, {bit});"]
        original = lines[i].removesuffix("mark();\n")
        lines[i] = original
        shifted = lines[:i]+["/* shift */\n"]+lines[i:]
        Observer(shifted).insert(fn, statement, "mark();")
        assert shifted[i+1] == original+"mark();\n"
        for replacement, count in [([], 0), ([original, original], 2)]:
            with pytest.raises(ValueError, match=f"found {count}") as error:
                Observer(lines[:i]+replacement+lines[i+1:]).insert(fn, statement, "mark();")
            print(bit, error.value)


def test_camera_shift_and_counts():
    from pathlib import Path
    from tools.pc.interp_census import instrument_camera

    lines = Path("src/main/camera.c").read_text().splitlines(True)
    marked = lines.copy()
    instrument_camera(marked)
    shifted = []
    for raw, result in zip(lines, marked[1:], strict=True):
        if raw != result:
            shifted.append("/* added above anchor */\n")
        shifted.append(raw)
    instrument_camera(shifted)
    assert [s for s in shifted if s != "/* added above anchor */\n"] == marked
    for stmt in ("CAM_FOLLOW_PLAYER();", "CAM_FOLLOW_TARGET();",
                 "cam->heading = D_800B5206[0] + 0x800;", "Camera_run_queued_command();"):
        i = next(i for i, line in enumerate(lines) if line.strip() == stmt)
        for replacement in [stmt+" /* change */;\n", lines[i]*2]:
            with pytest.raises(ValueError) as fault:
                instrument_camera(lines[:i]+[replacement]+lines[i+1:])
            print(fault.value)


def test_overlap_keeps_both_labels_and_simultaneous_sites():
    from io import StringIO
    from tools.pc.interp_census import ledger

    rows = trace(ROW+"\n"+NEXT, 2)
    reset = trace(ROW+"\n"+NEXT.replace("0 -2000", "3 -2000"), 2)
    out = StringIO()
    assert ledger({"a": rows, "b": reset}, {(25, 2, 1)}, out) == 2
    assert out.getvalue().splitlines() == [
        "a 2 3 0 1 25 2 1 scene motion",
        "b 2 3 0 1 25 2 1 main/camera.c:Camera_scene_reset[0]+main/camera.c:Camera_reset_to_player[1]",
    ]
    assert ledger({"a": rows}, {(25, 2, 2)}, out) == 0


@pytest.mark.parametrize("status", [1, 2, 130, None])
def test_release_failure(status):
    from types import SimpleNamespace
    from tools.pc.interp_census import replay

    with pytest.raises(ValueError, match="release replay exit") as error:
        replay(SimpleNamespace(command=None, main=lambda argv: status), "probe")
    print(error.value)


@pytest.mark.parametrize("fault", ["ninja", "timeout", "missing", "unreadable", "link"])
def test_observer_failure(monkeypatch, fault):
    import subprocess
    import sys
    from pathlib import Path
    from types import SimpleNamespace
    from tools.pc import interp_census as census, interp_probe

    monkeypatch.setenv("MJS_JOB_ID", "synthetic")
    monkeypatch.syspath_prepend(str(Path("tools/pc").resolve()))
    monkeypatch.setitem(sys.modules, "interp_probe", interp_probe)
    # Keep real source anchors, but never modify the checkout during this test.
    read = Path.read_text

    def source(path):
        if path == Path("src/main/camera.c"):
            if fault == "missing":
                raise FileNotFoundError(path)
            if fault == "unreadable":
                raise PermissionError(path)
        return read(path)

    def build(cmd, *, check, timeout):
        assert check and timeout > 0
        if fault == "timeout":
            raise subprocess.TimeoutExpired(cmd, timeout)
        if fault == "ninja":
            raise subprocess.CalledProcessError(7, cmd)

    def link(*args):
        raise subprocess.CalledProcessError(8, "link")

    monkeypatch.setattr(Path, "read_text", source)
    monkeypatch.setattr(Path, "write_text", lambda *args: None)
    monkeypatch.setattr(Path, "write_bytes", lambda *args: None)
    monkeypatch.setattr(Path, "mkdir", lambda *args, **kwargs: None)
    monkeypatch.setattr(subprocess, "run", build)
    monkeypatch.setitem(sys.modules, "test_pc_overlay", SimpleNamespace(build_game=link))
    expected = {"missing": FileNotFoundError, "unreadable": PermissionError,
                "timeout": subprocess.TimeoutExpired}.get(fault, subprocess.CalledProcessError)
    with pytest.raises(expected) as error:
        census.prepare()
    print(fault, error.value)
    if fault in ("ninja", "link"):
        assert error.value.returncode == (7 if fault == "ninja" else 8)


def test_hook_and_limit_faults():
    from tools.pc.interp_census import decisions

    # Eye changes by five, yaw by two and pitch by one. Either missing
    # hook loses the stationary cut if that hook alone fired.
    rows = trace(ROW+"\n"+NEXT, 2)
    for eye, angle, faults in ((5, 2, []), (4, 2, [(2, "false")]), (5, 1, [(2, "false")])):
        result = list(decisions(rows, eye, angle, 3))
        print(eye, angle, result)
        assert result == faults
    for bit in (1, 2):
        rows = trace(ROW+"\n"+ROW.replace("N7 1", "N7 2")[:-3]+f"{bit} 0", 2)
        assert list(decisions(rows, 0, 0, 3)) == []
        result = list(decisions(rows, 0, 0, 3 ^ bit))
        print("missing hook", bit, result)
        assert result == [(2, "miss")]


def test_persistent_output(tmp_path):
    from tools.pc.interp_census import active_card

    src = tmp_path / "walk.mcd"
    dst = tmp_path / "walk-2.0.mcd"
    entry = {"id": "walk", "card": {"files": 2}}
    cmd = ["--card1", str(src)]

    def run(argv, e=entry):
        cards = {"walk": src}
        assert active_card(lambda *args: argv, e, None, tmp_path, cards) == argv
        return cards["walk"]

    assert run(cmd) == dst
    assert run(cmd + ["--card1-scratch"], {}) == src
    assert run(["--save-card", "walk.mcd"], {"card": {"generate": True}}) == src
    for fault in ([], cmd[:1], cmd*2, cmd+["--card1-scratch"], ["--card1", str(dst)]):
        with pytest.raises(ValueError, match="unexpected persistent") as err:
            run(fault)
        print(fault, err.value)
    dst.touch()
    with pytest.raises(ValueError, match="stale active") as err:
        run(cmd)
    print(err.value)


def test_input_witnesses():
    from tools.pc.interp_census import check_inputs

    mouse = [trace(ROW, 1)[0]] * 1200
    for frame, look in zip(range(741, 1141, 20), [2000, -2000] * 10, strict=True):
        mouse[frame-1] = (*mouse[frame-1][:-1], look)
    check_inputs(mouse, "N7TURN")
    missing_view = mouse.copy()
    missing_view[739] = (*mouse[739][:3], 0, *mouse[739][4:])
    for rows, marker in [(mouse, ""), (mouse, "N7TURNx"), (mouse[:1120], "N7TURN"),
                         (missing_view, "N7TURN"), (mouse[1:], "N7TURN"),
                         (mouse[::-1], "N7TURN"), (mouse + [(1,)], "N7TURN")]:
        with pytest.raises(ValueError) as error:
            check_inputs(rows, marker)
        print(error.value)


@pytest.mark.parametrize("code,stdout", [(7, "pc_game: frames 2 reached"), (0, ""), (0, "pc_game: frames 1 reached")])
def test_replay_process(monkeypatch, code, stdout):
    import subprocess
    from tools.pc import interp_probe

    monkeypatch.setattr(subprocess, "run", lambda *a, **kw: subprocess.CompletedProcess([], code, stdout, ""))
    with pytest.raises(RuntimeError) as error:
        interp_probe.run("game", [], 2)
    print(error.value)


def test_report_dropped_overlap(tmp_path, monkeypatch):
    from tools.pc import interp_census as census

    monkeypatch.setenv("MML_MJS_JOBS", str(tmp_path))
    monkeypatch.setenv("MJS_JOB_ID", "capture")
    (tmp_path / "capture").mkdir()
    runs = {"mouse": trace(ROW+"\n"+NEXT, 2),
            "quick": trace(ROW+"\n"+NEXT.replace("0 -2000", "1 0"), 2),
            "opening": trace(ROW+"\n"+NEXT.replace("0 1 1 -2", "0 0 1 -2"), 2)}
    census.report(runs)
    assert len((tmp_path / "capture/overlap.txt").read_text().splitlines()) == 3
    monkeypatch.setattr(census, "ledger", lambda *args: 2)
    with pytest.raises(ValueError, match="incomplete overlap") as error:
        census.report(runs)
    print(error.value)


@pytest.mark.parametrize("fault,expected", [
    ("warning", "manifest warning"), ("none", "not enough values"),
    ("two", "too many values"), ("duplicate", "duplicate walk"),
    ("reserved", "duplicate mouse"), ("missing", "incomplete capture"),
    ("unreadable", "incomplete capture"), ("partial", "incomplete capture"),
    ("failed", "incomplete capture"), ("valid", None),
])
def test_manifest_capture(tmp_path, monkeypatch, fault, expected):
    """A stale run cannot supply a missing leg. Generated saves stop before 'at'."""
    import sys
    from pathlib import Path
    from types import SimpleNamespace
    from tools.pc import interp_census as census

    root = tmp_path / "build/pc/release-check"
    stale = root / "run-old"
    stale.mkdir(parents=True)
    (stale / "walk.log").write_text(ROW)
    entries = [{"id": "walk", "frames": 1}, {"id": "save", "card": {"generate": True, "at": 3}}]
    if fault == "duplicate":
        entries.append(entries[0])
    if fault == "reserved":
        entries.append({"id": "mouse", "frames": 1})

    def load(*, charged):
        assert charged
        return {"milestones": entries}, ["manifest warning"] if fault == "warning" else []

    def replay(release, binary):
        if fault == "none":
            return
        current = root / "run-new"
        current.mkdir()
        if fault == "two":
            (root / "run-extra").mkdir()
        if fault == "unreadable":
            (current / "walk.log").mkdir()
        elif fault != "missing":
            (current / "walk.log").write_text(ROW)
        (current / "save.log").write_text(ROW if fault == "partial" else ROW+"\n"+NEXT)
        if fault == "failed":
            raise ValueError("release replay exit 1")

    monkeypatch.chdir(tmp_path)
    monkeypatch.setitem(sys.modules, "release_check", SimpleNamespace(load=load))
    monkeypatch.setitem(sys.modules, "interp_probe", SimpleNamespace(run=lambda *args: (0, ROW)))
    monkeypatch.setattr(census, "prepare", lambda: "game")
    monkeypatch.setattr(census, "check_inputs", lambda *args: None)
    monkeypatch.setattr(census, "replay", replay)
    captured = {}
    monkeypatch.setattr(census, "report", captured.update)
    parse = census.trace
    monkeypatch.setattr(census, "trace", lambda text, end: parse(text, 1 if end > 2 else end))
    if expected:
        with pytest.raises(ValueError, match=expected) as error:
            census.main()
        print(fault, error.value)
    else:
        census.main()
        assert list(captured) == ["mouse", "quick", "opening", "walk", "save"]
        assert captured["save"] == parse(ROW+"\n"+NEXT, 2)


@pytest.mark.parametrize("fault", ["overlap", "play", "scene", "mouse"])
def test_missing_population(tmp_path, monkeypatch, fault):
    from tools.pc import interp_census as census

    monkeypatch.setenv("MML_MJS_JOBS", str(tmp_path))
    monkeypatch.setenv("MJS_JOB_ID", "capture")
    (tmp_path / "capture").mkdir()
    smooth = trace(ROW+"\n"+NEXT, 2)
    play = trace(ROW+"\n"+NEXT.replace("0 1 1 -2", "0 0 1 -2"), 2)
    cut = trace(ROW+"\n"+NEXT.replace("0 -2000", "1 0"), 2)
    runs = {"mouse": smooth, "quick": cut, "opening": play, "scene": smooth}
    if fault == "overlap":
        runs["quick"] = trace(ROW+"\n"+NEXT.replace("0 -2000", "1 0").replace("-2 6", "-3 6"), 2)
    elif fault == "play":
        runs["opening"] = smooth
    elif fault == "scene":
        runs["mouse"] = runs["scene"] = play
    else:
        runs["mouse"] = cut
    with pytest.raises(ValueError, match="missing overlap or capture class") as error:
        census.report(runs)
    print(fault, error.value)


@pytest.mark.parametrize("bit,stmt,positions", [
    (36, "cam->heading = D_800B5206[0] + 0x800;", [3]),
    (37, "cam->heading = D_800B5206[0] + 0x800;", [0, 1, 2]),
    (38, "PS1_RAM_REF(s32, Camera_yaw[0]) = D_800B5206[0] + 0x800;", [0]),
    (39, "cam->heading = CAM_TARGET()->rot.y + 0x800;", [0]),
    (40, "cam->heading = D_800B5206[0] + 0x800;", [4]),
])
def test_branch_mark(bit, stmt, positions):
    from pathlib import Path
    from tools.pc.interp_census import instrument_camera, decisions

    lines = Path("src/main/camera.c").read_text().splitlines(True)
    hits = [i+1 for i, s in enumerate(lines) if s.strip() == stmt]
    instrument_camera(lines)
    for pos in positions:
        line = hits[pos]
        guard = "" if bit == 36 else f"if (n7_previous != {bit}) "
        expected = f"n7_path = {bit}; {guard}n7_events |= 1ull << {bit};"
        assert expected in lines[line]
        broken = lines[line].replace(expected, "")
        with pytest.raises(AssertionError) as fault:
            assert expected in broken
        print("missing mark", line, fault.value)
    pair = trace(ROW+"\n"+ROW.replace("N7 1", "N7 2")[:-3]+f"{1 << bit} 0", 2)
    assert not list(decisions(pair, 1024, 96, 1 << bit))
    assert list(decisions(pair, 1024, 96, 0)) == [(2, "miss")]


def test_shard_ancestors():
    from tools.pc.interp_census import partition

    entries = [{"id": str(i)} for i in range(373)]
    entries[5]["start"] = "2"
    entries[2]["start"] = "0"
    selected, owned = partition(entries, 1)
    assert [e["id"] for e in selected[:4]] == ["0", "1", "2", "5"]
    assert len(owned) == 93 and "0" not in owned and "2" not in owned
    assert [len(partition(entries, i)[1]) for i in range(4)] == [94, 93, 93, 93]
    for bad, index in [(entries[:-1], 1), (entries, -1), (entries, 4)]:
        with pytest.raises(ValueError, match="unexpected shard") as fault:
            partition(bad, index)
        print(fault.value)
    entries[2]["start"] = "absent"
    with pytest.raises(ValueError, match="missing ancestor") as fault:
        partition(entries, 1)
    print(fault.value)


@pytest.mark.parametrize("axis", [6, 7, 8])
@pytest.mark.parametrize("sign", [-1, 1])
def test_halfword_eye(axis, sign):
    a = ROW.split()
    b = a.copy()
    b[1] = "2"
    a[axis], b[axis] = ("32767", "-32768")[::sign]
    rows = trace(" ".join(a)+"\n"+" ".join(b), 2)
    assert list(pairs(rows)) == [(2, "", (1, 0, 0))]


def test_outlier_rows():
    from io import StringIO
    from tools.pc.interp_census import outliers

    stream = StringIO()
    runs = {}
    for name, x, y, yaw, mask in [
            ("wrap", 32767, -32768, 0, 0), ("turn", 0, 0, 97, 0),
            ("eye", 1, 1026, 0, 0), ("edge", 0, 1024, 96, 0), ("cut", 0, 1200, 200, 1)]:
        runs[name] = trace(f"N7 1 3 2 0 1 {x} 0 0 0 0 1 5 0 0 0 0 0\n"
                           f"N7 2 3 2 0 1 {y} 0 0 {yaw} 0 1 5 0 0 0 {mask} 0", 2)
    outliers(runs, stream, 1024, 96)
    from tools.pc.interp_census import verify_outliers
    lines = stream.getvalue().splitlines(True)
    assert verify_outliers(runs, StringIO(stream.getvalue()), 1024, 96) == 3
    for bad in [lines[1:], lines[:-1], lines + lines[-1:], lines[:1] + lines[:0:-1]]:
        with pytest.raises(ValueError) as error:
            verify_outliers(runs, StringIO("".join(bad)), 1024, 96)
        print(error.value)
    for column in range(2, 20):
        fields = lines[1].split()
        fields[column] = "bad" if column == 19 else str(int(fields[column])+1)
        with pytest.raises(ValueError, match="wrong ledger row") as fault:
            verify_outliers(runs, StringIO(lines[0]+" ".join(fields)+"\n"+"".join(lines[2:])), 1024, 96)
        print("changed column", column, fault.value)
    assert stream.getvalue().splitlines()[1:] == [
        "wrap 2 3 2 0 1 5 5 1 0 0 0 0 0 0 0 -65535 0 0 wrap-only",
        "turn 2 3 2 0 1 5 5 0 0 0 97 0 0 0 0 0 0 0 turn",
        "eye 2 3 2 0 1 5 5 1025 0 0 0 0 0 0 0 1025 0 0 eye",
    ]


def test_combine(tmp_path):
    import gzip
    from tools.pc.interp_census import read_shards

    entries = [{"id": str(i), "frames": 1} for i in range(373)]
    entries[1].update(card={"generate": True, "at": 2}, frames=3)
    folders = [tmp_path / str(i) for i in range(4)]
    for folder in folders:
        folder.mkdir()
    for i in range(373):
        (folders[i % 4] / f"{i}.gz").write_bytes(gzip.compress((ROW+"\n").encode()))
    for name, end in (("quick", 1800), ("opening", 12000), ("mouse", 1200)):
        with gzip.open(folders[0] / (name+".gz"), "wt") as out:
            for n in range(1, end+1):
                print(ROW.replace("N7 1", f"N7 {n}"), file=out)
    assert len(read_shards(entries, folders)) == 376
    for bad, dirs in [(entries, folders[:3]), (entries, folders[::-1]),
                      (entries + entries[:1], folders), (entries, [folders[0]]*4)]:
        with pytest.raises(ValueError) as fault:
            read_shards(bad, dirs)
        print(fault.value)
    path = folders[0] / "0.gz"
    path.unlink()
    with pytest.raises(ValueError, match="wrong files"):
        read_shards(entries, folders)
    for broken in (b"bad", gzip.compress(b"")[:-2], gzip.compress(ROW.encode()),
                   gzip.compress(b"junk\n"), gzip.compress((NEXT+"\n").encode())):
        path.write_bytes(broken)
        with pytest.raises((ValueError, OSError, EOFError)) as fault:
            read_shards(entries, folders)
        print(fault.value)


@pytest.mark.parametrize("bit", [41, 42, 43])
def test_extra_site(bit):
    from tools.pc.interp_census import decisions

    pair = trace(ROW+"\n"+ROW.replace("N7 1", "N7 2")[:-3]+f"{1 << bit} 0", 2)
    assert not list(decisions(pair, 1024, 96, 1 << bit))
    assert list(decisions(pair, 1024, 96, 0)) == [(2, "miss")]


@pytest.mark.parametrize("stmt,pos,token", [
    ("camera->home.w[0] = Player_work_pos[0];", 0, "1ull << 46"),
    ("CAM_FOLLOW_PLAYER();", 0, "1ull << 44"), ("CAM_FOLLOW_PLAYER();", 1, "1ull << 44"),
    ("CAM_FOLLOW_TARGET();", 1, "1ull << 45"),
    ("yaw = ratan2(target[0] - eye[0], target[2] - eye[2]) + 0x800;", 0, "dist <= 2 ? 8 : 9")])
def test_position_and_radius(stmt, pos, token):
    from pathlib import Path
    from tools.pc.interp_census import instrument_camera

    lines = Path("src/main/camera.c").read_text().splitlines(True)
    line = [i+1 for i, s in enumerate(lines) if s.strip() == stmt][pos]
    broken = lines.copy()
    broken[line-1] = ""
    with pytest.raises(ValueError) as fault:
        instrument_camera(broken)
    print(fault.value)
    instrument_camera(lines)
    assert token in lines[line]
    for path in (8, 9):
        assert trace(ROW.replace(" 1 5 ", f" 3 {path} "), 1)[0][8][:2] == (3, path)


def test_refresh_chain():
    from tools.pc.interp_census import selected_entries
    entries = [{"id": "x"}, {"id": "y"}, {"id": "z", "start": "x"}]
    assert selected_entries(entries, {"z"}) == [entries[0], entries[2]]
    for missing in [set(), {"absent"}, {"z", "absent"}]:
        with pytest.raises(ValueError) as fault:
            selected_entries(entries, missing)
        print(fault.value)


def test_fall_edges():
    from tools.pc.interp_census import void_fall

    def drop(speed, count):
        return trace("\n".join(f"N7 {i+1} 0 0 0 1 0 0 0 0 0 1 5 0 "
                               f"{(i*speed+32768)%65536-32768} 0 0 0"
                               for i in range(count+1)), count+1)
    assert void_fall(drop(1025, 128))
    for speed, count in [(1024, 128), (1025, 127), (-1025, 128)]:
        with pytest.raises(AssertionError):
            assert void_fall(drop(speed, count))
        print("refused fall", speed, count)


def test_joint_budget():
    from tools.pc.interp_census import tightest
    played = ({(25, 10): 999, (36, 13): 1}, 1000, 1000)
    aim = ({(49, 11): 99, (49, 12): 1}, 100, 100)
    assert tightest([played]) == (5, 10)
    assert tightest([played, aim]) == (7, 11)
    for hist, total, scale, wrong in [(*played, (6, 13)), (*aim, (7, 12))]:
        with pytest.raises(AssertionError):
            assert tightest([(hist, total, scale)]) == wrong
        assert tightest([(hist, total-1, scale)]) == wrong
        print("refused wider pair", wrong)
    with pytest.raises(ValueError, match="empty limit"):
        tightest([({}, 0, 100)])


def test_refresh_values(tmp_path):
    import gzip
    from tools.pc.interp_census import refresh_rows
    runs = {"aim": trace(ROW, 1)}
    path = tmp_path / "aim.gz"
    for text in ["", ROW, "junk\n", ROW.replace("-5", "-4")+"\n",
                 ROW[:-3]+"1 0\n", ROW+"\n"+NEXT+"\n"]:
        path.write_bytes(gzip.compress(text.encode()))
        with pytest.raises(ValueError) as fault:
            refresh_rows(runs, tmp_path, ["aim"])
        print(fault.value)
    with pytest.raises(ValueError, match="wrong refresh files"):
        refresh_rows(runs, tmp_path, ["other"])
    path.write_bytes(gzip.compress((ROW[:-3]+f"{1 << 46} 0\n").encode()))
    with pytest.raises(ValueError, match="wrong refresh files") as error:
        refresh_rows(runs, tmp_path, ["aim", "aim"])
    print(error.value)
    refresh_rows(runs, tmp_path, ["aim"])
    assert runs["aim"][0][7] == 1 << 46


def test_other_motion_and_orders():
    import random
    from collections import Counter
    from tools.pc.interp_census import tightest, void_fall

    rng = random.Random(2305)
    for name, steps in [
            ("jump", list(range(-64, 65, 2))*8),
            ("lift", [24]*300 + [-24]*300),
            ("land", [rng.randrange(1100, 2049) for _ in range(120)] + [0]*30),
            ("reverse", ([1400]*80 + [-1400]*80)*3),
            ("fall", [rng.randrange(1025, 2049) for _ in range(140)])]:
        rows = []
        y = 31000
        for dy in [0, *steps]:
            y = (y + dy + 32768) % 65536 - 32768
            rows.append((None,)*8 + ((1, 5, rng.randrange(100), y, 3),))
        print(name, void_fall(rows))
        assert void_fall(rows) == (name == "fall")
    for _ in range(40):
        sets = [[(rng.randrange(65), rng.randrange(10)) for _ in range(n)]
                for n in (1000, 100, 200)]
        # Exhaust all integer pairs in order, allowing 1, 1 and 2 misses.
        want = next((e, a) for e in range(9) for a in range(10)
                    if all(sum(d > e*e or t > a for d, t in points) <= allowed
                           for points, allowed in zip(sets, (1, 1, 2))))
        cases = [(Counter(s), len(s), factor) for s, factor in zip(sets, (1000, 100, 100))]
        rng.shuffle(cases)
        assert tightest(cases) == want
    print("40 exhaustive budget comparisons")


def test_origin_cut(tmp_path):
    import gzip
    from tools.pc.interp_census import verify_turns
    first = ROW.replace(" 1 5 ", " 3 9 ")
    second = first.replace("N7 1", "N7 2").replace("4095", "2047")
    runs = {"look": trace(first+"\n"+second, 2)}
    for mask in (0, 1 << 47):
        text = first+"\n"+second[:-3]+f"{mask} 0\n"
        (tmp_path/"look.gz").write_bytes(gzip.compress(text.encode()))
        if mask:
            verify_turns(runs, tmp_path)
        else:
            with pytest.raises(ValueError, match="wrong origin cuts") as error:
                verify_turns(runs, tmp_path)
            print(error.value)


@pytest.mark.parametrize("path", [*range(10), 36, 37, 38, 39, 40])
def test_follow_placement(path):
    from io import StringIO
    from tools.pc.interp_census import decisions, ledger, outliers, verify_outliers

    # A 257-unit displacement across the signed seam. No entry bit, even
    # for continued lock. Keep the camera inside both fallback thresholds.
    rows = trace(f"N7 1 3 0 1 1 0 0 0 0 0 1 {path} 32767 0 0 0 0\n"
                 f"N7 2 3 0 1 1 257 0 0 0 0 1 {path} -32512 0 0 0 0", 2)
    expected = "player-placement" if path in {5, 7, 36, 38, 40} else ""
    assert list(pairs(rows)) == [(2, expected, (66049, 0, 0))]
    assert not list(decisions(rows, 1393, 1488, 0))
    stream = StringIO()
    runs = {"placed": rows}
    ledger(runs, {(66049, 0, 0)}, stream)
    assert stream.getvalue().endswith((expected or "scene motion")+"\n")
    stream = StringIO()
    outliers(runs, stream, 256, 128)
    assert verify_outliers(runs, StringIO(stream.getvalue()), 256, 128) == int(not expected)


@pytest.mark.parametrize("start,path,yaw,look,reason", [
    (5, 5, 511, 0, "follow-snap"), (5, 5, 532, 0, ""),
    (5, 5, 531, 0, "follow-snap"), (5, 5, 1557, 0, "follow-snap"),
    (5, 5, 511, -1, ""), (5, 5, 511, 1, ""),
    (7, 5, 511, 0, ""), (5, 7, 511, 0, "")])
def test_lift_snap(start, path, yaw, look, reason):
    from io import StringIO
    from tools.pc.interp_census import decisions, outliers, verify_outliers

    rows = trace(f"N7 1 19 7 0 1 0 0 0 1044 0 1 {start} 0 0 0 0 0\n"
                 f"N7 2 19 7 0 1 405 0 0 {yaw} 0 1 {path} 0 0 0 0 {look}", 2)
    assert list(pairs(rows))[0][1] == reason
    assert not list(decisions(rows, 1393, 1488, 0))
    stream = StringIO()
    runs = {"lift": rows}
    outliers(runs, stream, 128, 128)
    assert verify_outliers(runs, StringIO(stream.getvalue()), 128, 128) == int(not reason)


def test_follow_motion_faults(monkeypatch):
    from tools.pc import interp_census as census

    # Recorded Uptown run, followed by independent boundary controls.
    for step, expected in [((104, 2, 7), ""), ((0, -128, 0), ""),
                           ((0, -128, 1), "player-placement"),
                           ((-100, 0, 100), "player-placement")]:
        x, y, z = step
        rows = trace("N7 1 8 0 0 1 1902 -306 -288 2944 4048 1 5 1150 -100 -438 0 0\n"
                     f"N7 2 8 0 0 1 2006 -304 -281 2944 4048 1 5 {1150+x} {-100+y} {-438+z} 0 0", 2)
        assert list(pairs(rows))[0][1] == expected
        assert not list(census.decisions(rows, 1393, 1488, 0))
        with monkeypatch.context() as fault:
            fault.setattr(census, "PLAYER_STEP", 4096 if expected else 100)
            actual = list(pairs(rows))[0][1]
            print("wrong player threshold", step, "expected", expected or "motion", "got", actual or "motion")
            assert actual != expected
            assert list(census.decisions(rows, 1393, 1488, 0)) == [(2, "false" if expected else "miss")]


def test_key_cut_witness():
    import re
    from pathlib import Path
    from tools.pc.camera_stores import functions
    from tools.pc.interp_census import PLACEMENTS

    expected = ["Camera_scene_reset", "Camera_reset_to_player", "Camera_start_player",
                "Camera_reset_behind_player", "Camera_run_queued_command"]
    restore = "Camera_work = Camera_saved_work;"

    def hook_site(source, hook):
        n = source.count("\n", 0, hook.start()) + 1
        assert source.splitlines()[n-1].strip() == "PC_HOOK(key_cut);"
        fn = functions(source)[n]
        if fn == "Camera_run_queued_command":
            # Case 3 saves the pose. Only case 4 restores it.
            assert re.findall(r"^\s*case (\d+):", source[:hook.start()], re.M)[-1] == "4"
        return fn

    hits = []
    for folder in ("src/main", "src/ovl"):
        for path in Path(folder).rglob("*.c"):
            source = path.read_text()
            for hook in re.finditer(r"\bkey_cut\b", source):
                assert path == Path("src/main/camera.c")
                hits.append(hook_site(source, hook))

    def compare(found, placements):
        assert sorted(found) == sorted(expected)
        assert [(i, fn) for i, (name, fn, _) in placements.items()
                if name == "main/camera.c" and fn in found] == list(enumerate(expected))
        assert [placements[i][2] for i in range(5)] == [
            *(f"void {fn}(void) {{" for fn in expected[:4]), restore]

    compare(hits, PLACEMENTS)
    for wrong in (hits[1:], hits+hits[:1], hits+["another"]):
        with pytest.raises(AssertionError):
            compare(wrong, PLACEMENTS)
        print("refused hook list", wrong)
    with pytest.raises(AssertionError):
        compare(hits, {k: v for k, v in PLACEMENTS.items() if k != 4})
    print("refused missing census restore")
    save = "Camera_saved_work = Camera_work;"
    with pytest.raises(AssertionError):
        compare(hits, {**PLACEMENTS, 4: ("main/camera.c", expected[4], save)})
    source = Path("src/main/camera.c").read_text()
    moved = source.replace("PC_HOOK(key_cut);", "").replace(save, "PC_HOOK(key_cut);\n        "+save)
    with pytest.raises(AssertionError):
        hook_site(moved, re.search(r"\bkey_cut\b", moved))
    print("refused save instead of restore on either side")


def test_repeated_branches(monkeypatch):
    from pathlib import Path
    from tools.pc import interp_census as census

    def branches():
        lines = Path("src/main/camera.c").read_text().splitlines(True)
        census.instrument_camera(lines)
        for statement, paths in [
                ("cam->heading = D_800B5206[0] + 0x800;", [37, 37, 37, 36, 40]),
                ("CAM_FOLLOW_PLAYER();", [44, 44, None]),
                ("CAM_FOLLOW_TARGET();", [None, 45])]:
            found = [line for line in lines if line.splitlines()[0].strip() == statement]
            for line, bit in zip(found, paths, strict=True):
                if bit is None:
                    assert "n7_events" not in line
                else:
                    assert f"1ull << {bit};" in line

    branches()
    monkeypatch.setitem(census.ENTRIES, 36, [(census.STEP, census.HEADING, 3, 5)])
    with pytest.raises(AssertionError):
        branches()
    print("refused first-follow mark on third heading")


def test_camera_branch_context():
    from pathlib import Path
    from tools.pc.interp_census import instrument_camera

    lines = Path("src/main/camera.c").read_text().splitlines(True)
    hits = [i for i, line in enumerate(lines) if line.strip() in {
        "CAM_FOLLOW_PLAYER();", "CAM_FOLLOW_TARGET();", "cam->heading = D_800B5206[0] + 0x800;"}]
    assert len(hits) == 10
    for i in hits:
        broken = lines.copy()
        # The last heading follows another counted site. Change the label
        # above that call so that both occurrence counts remain intact.
        j = i-2 if lines[i-1].strip() == "CAM_FOLLOW_PLAYER();" else i-1
        broken[j] = "changed_context();\n"
        with pytest.raises(ValueError, match="expected after") as fault:
            instrument_camera(broken)
        print(fault.value)

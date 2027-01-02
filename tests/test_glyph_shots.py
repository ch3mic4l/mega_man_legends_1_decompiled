"""tools/pc/glyph_shots.py refuses what it did not see: the tool from its command line, with a stand-in for the game that answers its options (the
game itself runs on the card and needs the disc) and one thing wrong at a time."""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest import mock

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/pc")]
import glyph_shots  # noqa: E402
import scale_play  # noqa: E402

GAME = r"""#!%s
import json, os, sys
a, fault = sys.argv[1:], os.environ.get("FAULT", "")
def values(name, n):
    return [a[i + 1:i + 1 + n] for i, x in enumerate(a) if x == name]
options = [v[0] for v in values("--option", 1)]
off = "--glyphs" in a
layout = next((o.split("=")[1] for o in options if o.startswith("controls.button_pictures=")), "off")
effect = [o for o in options if o.startswith("graphics.")]
if fault != "no device": print("GLYPH_DEVICE %%s from pass 1" %% os.environ["GLYPH_DEVICE"][2:].split(",")[0])
if "--window" in a and fault != "original renderer": print("pc_game: renderer=vulkan (a card)")
if fault == "fallback" and "--window" in a: print("pc_game: scale 8 does not fit this graphics device; using scale 2")
if layout != "off" and fault != "no pictures": print("GLYPH_PICTURES 8 layout %%d" %% {"ybax": 2, "xaby": 3, "shapes": 4}[layout])
dumps = values("--dump-at", 2)
for i, (m, path) in enumerate(dumps):
    if fault == "lost moment" and i == 3: continue
    late = fault == "another vblank" and layout == "xaby" and i == 5
    print("pc_game: dumped moment %%s (320x240) to %%s: pass=%%d cd=1 since=1 vblank=%%d stage=0" %% (m, path, 1200 + i, 2400 + 10 * i + late))
for path, in values("--ramhash", 1):
    rows = [{"n": i, "kind": "cd", "frame": i, "window": 0, "stage": 0, "pages": [i, 7]} for i in range(9)]
    if fault == "another byte" and layout == "shapes": rows[6]["pages"][1] = 8
    if fault == "short chain" and layout == "ybax": rows.pop()
    if fault == "empty chain": rows = []
    if fault == "missing one" and layout == "ybax": rows.pop(3)
    if fault == "missing both": rows.pop(3)
    if fault == "doubled one" and layout == "xaby": rows.insert(3, dict(rows[3]))
    if fault == "doubled both": rows.insert(3, dict(rows[3]))
    if fault == "reordered one" and layout == "shapes": rows[3], rows[4] = rows[4], rows[3]
    if fault == "reordered both": rows[3], rows[4] = rows[4], rows[3]
    if fault == "missing off" and layout == "off": rows.pop(3)
    if fault == "bool index": rows[1]["n"] = True
    json.dump({"checkpoints": rows}, open(path, "w"))
W, H = 1280, 960
if fault == "small window": W = 640
for n, path in values("--dump-frame", 2):
    if fault == "lost picture" and n == "2450": continue
    rows = [bytearray(bytes((20, 30, 80)) * W) for _ in range(H)]
    if not off and not (fault == "no button" and effect):
        shift = 2 if fault == "smeared" and effect else 0
        for y in range(100, 148):
            for x in range(48): rows[y][3 * (200 + x + shift):3 * (201 + x + shift)] = bytes((230, 230, 230) if x // 8 %% 2 else (200, 20, 20))
    data = b"P6\n%%d %%d\n255\n" %% (W, H) + b"".join(rows)
    open(path, "wb").write(data[:-5] if fault == "half a picture" else data)
print("pc_game: frames %%s reached" %% values("--frames", 1)[0][0])
sys.exit(7 if fault == "exit status" else 0)
""" % sys.executable


@pytest.fixture(autouse=True)
def environment_as_before():
    """The tool sets MML_VK=1 for its own process; left behind, it turns the renderer on for every later test of this pytest worker."""
    before = dict(os.environ)
    yield
    names = {n for n in {*before, *os.environ} - {"PYTEST_CURRENT_TEST"} if before.get(n) != os.environ.get(n)}
    assert not names, f"the test left the environment changed: {sorted(names)}"


@pytest.fixture
def tool(tmp_path, monkeypatch):
    (ROOT / "build/pc").mkdir(parents=True, exist_ok=True)
    monkeypatch.setattr(glyph_shots.probe_link, "link", lambda *a, **k: None)
    monkeypatch.setattr(glyph_shots.game_run, "disc_args", lambda *a, **k: [])

    def run(fault, *args):
        monkeypatch.setenv("FAULT", fault)
        return glyph_shots.main([*args, "--jobs", "1"])
    # a folder no other test or pytest worker has: tmp_path's name comes again in every worker, and the tool's own files have fixed names
    with mock.patch.dict(os.environ), tempfile.TemporaryDirectory(prefix="test_glyph_shots-", dir=ROOT / "build/pc") as folder:
        program = Path(folder) / "game"
        program.write_text(GAME)
        program.chmod(0o755)
        monkeypatch.setattr(glyph_shots, "PROGRAM", program)
        monkeypatch.setattr(glyph_shots, "FILES", Path(folder))
        if os.environ.get("GLYPH_SHOTS_INNER"):
            with open(os.environ["GLYPH_SHOTS_INNER"], "a") as used:
                used.write(json.dumps([str(glyph_shots.PROGRAM.parent), str(glyph_shots.FILES)]) + "\n")
        yield run


WAYS = {"out": ("--only", "talk", "--looks", "ybax", "--scales", "4"), "memory": ("--memory", "--only", "talk"), "effects": ("--effects", "smooth")}


def start(tool, tmp_path, way, fault):
    return tool(fault, *WAYS[way], *(("--out", str(tmp_path / "out")) if way == "out" else ()))


def test_whole_runs_pass(tool, tmp_path, capsys):
    start(tool, tmp_path, "out", "")
    assert len(list((tmp_path / "out").glob("talk-*-ybax-4x.png"))) == 24 and "1 runs, 24 pictures" in capsys.readouterr().out
    start(tool, tmp_path, "memory", "")
    assert "PASS talk: glyph_shots: compared 27 checkpoints in 3 pairs, 24 moments" in capsys.readouterr().out
    start(tool, tmp_path, "effects", "")
    assert "PASS effects smooth" in capsys.readouterr().out


@pytest.mark.parametrize("way, fault, said", [
    ("out", "exit status", "exit status 7"), ("memory", "exit status", "exit status 7"), ("effects", "exit status", "exit status 7"),
    ("out", "no device", "talk-survey"), ("memory", "no device", "memory"),
    ("out", "lost moment", "1 moments did not come"), ("effects", "lost moment", "1 moments did not come"),
    ("memory", "lost moment", "ended at 23, not at 24"),
    ("out", "small window", "the window is 640x960"), ("effects", "small window", "the window is 640x960"),
    ("out", "fallback", "does not fit this graphics device"), ("effects", "fallback", "does not fit this graphics device"),
    ("out", "original renderer", "no renderer=vulkan"), ("effects", "original renderer", "no renderer=vulkan"),
    ("memory", "another byte", "shapes differs from off: first checkpoint 6"),
    ("memory", "another vblank", "xaby differs from off: first checkpoint None, moments differ"),
    ("memory", "short chain", "has 9 checkpoints, the ybax side 8"), ("memory", "empty chain", "missing or empty"),
    ("memory", "no pictures", "has to be in the log of the ybax side"),
    ("effects", "no button", "from the plain picture"), ("effects", "smeared", "from the plain picture")])
def test_one_thing_wrong_is_refused(tool, tmp_path, way, fault, said):
    with pytest.raises(SystemExit) as e:
        start(tool, tmp_path, way, fault)
    assert said in str(e.value)


@pytest.mark.parametrize("fault, said", [
    ("missing one", "the ybax side: checkpoint 3 has n=4, expected 3"),
    ("missing both", "the off side: checkpoint 3 has n=4, expected 3"),
    ("missing off", "the off side: checkpoint 3 has n=4, expected 3"),
    ("doubled one", "the xaby side: checkpoint 4 has n=3, expected 4"),
    ("doubled both", "the off side: checkpoint 4 has n=3, expected 4"),
    ("reordered one", "the shapes side: checkpoint 3 has n=4, expected 3"),
    ("reordered both", "the off side: checkpoint 3 has n=4, expected 3"),
    ("bool index", "the off side: checkpoint 1 has n=True, expected 1"),
])
def test_checkpoint_index_is_checked(tool, tmp_path, fault, said):
    with pytest.raises(SystemExit) as e:
        start(tool, tmp_path, "memory", fault)
    assert said in str(e.value)


@pytest.mark.parametrize("fault, error", [("lost picture", FileNotFoundError), ("half a picture", scale_play.Problem)])
def test_a_picture_missing_or_cut_short_ends_the_tool(tool, tmp_path, fault, error):
    with pytest.raises(error):
        start(tool, tmp_path, "out", fault)


@pytest.mark.parametrize("args", [[], ["--memory", "--out", "/nowhere"], ["--out", str(ROOT / "build/pictures")]])
def test_calls_it_does_not_know(tool, args):
    with pytest.raises(SystemExit) as e:
        tool("", *args)
    assert e.value.code == 2


def test_workers_side_by_side_do_not_meet(tmp_path):
    """Four pytest processes at once, as `-n` starts them, each with the same tmp_path names: two of whole runs beside two of refused ones.
    Whether two that share a file meet is luck, so each test also writes down its folders, and no folder may come twice."""
    if os.environ.get("GLYPH_SHOTS_INNER"):
        pytest.skip("this is one of the four")
    tests = ["test_whole_runs_pass", "test_one_thing_wrong_is_refused", "test_whole_runs_pass", "test_one_thing_wrong_is_refused"]

    def worker(i):
        return subprocess.run([sys.executable, "-m", "pytest", "-q", "-p", "no:cacheprovider", "--basetemp", str(tmp_path / f"w{i}"),
                               f"tests/test_glyph_shots.py::{tests[i]}"], cwd=ROOT, capture_output=True, text=True,
                              env={**os.environ, "GLYPH_SHOTS_INNER": str(tmp_path / f"used{i}")})
    with ThreadPoolExecutor(4) as pool:
        for p in pool.map(worker, range(4)):
            assert p.returncode == 0 and " passed" in p.stdout, p.stdout[-3000:]
    used = [json.loads(line) for i in range(4) for line in (tmp_path / f"used{i}").read_text().splitlines()]
    assert len(used) == 2 * (1 + 21), "each test of the four wrote its folders down"
    for kind, folders in zip(("program", "files"), zip(*used)):
        assert len(set(folders)) == len(folders), f"two tests share the folder of their {kind}"

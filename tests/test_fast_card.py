"""MML_CARD_REAL=1 after make pc, inside a disposable game-data job."""
import fcntl
import os
import random
from pathlib import Path
import subprocess
import sys
import tempfile

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import fast_card as fc

real = pytest.mark.skipif(os.getenv("MML_CARD_REAL") != "1", reason="requires disposable pc_game job")


@pytest.fixture
def folder():
    fc.CARDS.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir="build/pc") as tmp:
        yield Path(tmp)


@real
def test_lock(folder):
    base = folder / "lock.mcd"
    with (folder / "lock-2.0.mcd.lock").open("wb") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        for setting in ("off", "on"):
            child = subprocess.run([fc.PROGRAM, "--frames", "1", "--no-card2", "--card1", base,
                                    "--option", "game.fast_loading=" + setting], capture_output=True)
            assert child.returncode == 2 and b"in use" in child.stderr, child.stderr[-400:]
            assert not base.exists() and not (folder / "lock-2.0.mcd").exists()


@real
@pytest.mark.parametrize("kind,expected", [("none", "2.2.1"), ("full", "2.3.1"), ("unformatted", "2.4.5")])
def test_error(folder, kind, expected):
    card = folder / "error.mcd"
    image = bytearray(131072)
    if kind == "full":
        image = fc.fill(fc.seed(folder.name + ".mcd"), 15, False)
        for i in range(128, 2048, 128):
            image[i+127] ^= image[i+10] ^ ord("Z")
            image[i+10] = ord("Z")
    card.write_bytes(image)
    args = ["--no-card1"] if kind == "none" else ["--card1", card, "--card1-scratch"]
    twins = []
    for setting in ("off", "on"):
        out = fc.game([*args, "--no-audio", "--trace-state", "--frames", "4700",
                       "--option", "game.fast_loading="+setting, *fc.CONTINUE[:12]])
        rows = [line.split() for line in out.splitlines() if line.startswith("card-time ")]
        assert [int(r[1]) for r in rows] == list(range(1, 4702))
        print(kind, setting, rows[-1], flush=True)
        assert all(r[7] == expected and r[-1] == "0" for r in rows[-30:])
        twins.append([r[1:3] + r[4:-1] for r in rows])
    assert twins[0] == twins[1] and card.read_bytes() == image


@real
@pytest.mark.parametrize("count", [1, 15])
def test_support_car(folder, count):
    name = folder.name + ".mcd"
    fc.game(["--no-audio", "--press-file", "config/pc_play_citygate.press", "--frames", "26570",
             "--save-at", "pass:26560", "0", "--save-card", name, "--save-entry", "1",
             "--save-pos", "-3306,-1,1664,1024", "--save-car", "3,1"])
    source = fc.fill((fc.CARDS / name).read_bytes(), count, False)
    video = (["--renderer", "vulkan", "--window", "--jev-record"]
             if os.getenv("MML_CARD_WINDOW") == "1" else ["--no-audio"])
    twins = []
    traces = {}
    for setting in (("off", "on") if count == 1 else ("on", "off")):
        log = folder / (setting + ".jev")
        path = folder / (setting + ".mcd")
        path.write_bytes(source)
        out = fc.game([*video, "--trace-state", "--press-file", "config/pc_play_savepoint.press",
                       "--frames", "12500", "--card1", path, "--option", "game.fast_loading="+setting,
                       "--jev-log", log, "--jev-step", "1", "--jev-ramdump", "12499"])
        rows = [line.split() for line in out.splitlines() if line.startswith("card-time ")]
        assert [int(r[1]) for r in rows] == list(range(1, 12502))
        print("support", count, setting, rows[-1], flush=True)
        for before, after in zip(rows, rows[1:]):
            if before[7] != after[7] or before[-2:] != after[-2:]:
                print(" ".join(after))
        # card_model.c increments generation on create AND on write.
        assert rows[-1][7] == "1.5.4" and rows[-1][-2:] == [str(2 if count == 1 else 1), "0"]
        data = (folder / (setting + "-2.0.mcd")).read_bytes()
        ram = Path(f"{log}.12499.ram").read_bytes()
        assert len(ram) == 2097152 and len(data) == 131072 and data[256] == 0x51
        assert source[256] == (0xa0 if count == 1 else 0x51)
        assert path.read_bytes() == source and data[16384:24576] != source[16384:24576]
        twins.append((data, ram))
        if "--window" in video:
            traces[setting] = out
    # Run both comparisons even if one fails. No bytes are masked.
    def compare(left, right):
        return left[0] == right[0], left[1] == right[1]

    card_equal, ram_equal = compare(*twins)
    print("controlled", count, "card", card_equal, "RAM", ram_equal, flush=True)
    assert card_equal and ram_equal
    rng = random.Random(7016)
    for side in (0, 1):
        for i in [0x4000 + j for j in (0x1eff, 0x1f0b, 0x1f0c, 0x1f13, 0x1f14, 0x1f24, 0x1f28)] + [
                rng.randrange(len(data)) for _ in range(32)]:
            broken = bytearray(twins[side][0])
            broken[i] ^= 1
            assert compare((broken, ram), twins[1-side]) == (False, True)
        assert compare((data, ram[:-1]), twins[1-side]) == (True, False)
    for setting, out in traces.items():
        check_audio(out, setting)


def audio_rows(out, setting, *, verbose=False):
    rows, waits = [], []
    for line in out.splitlines():
        if line.startswith("card-audio"):
            tag, *fields = line.split()
            assert tag == "card-audio" and len(fields) == 10 and all(x.isdecimal() for x in fields)
            row = list(map(int, fields))
            assert row[:2] == [len(rows)+1, 1]
            rows.append(row)
        elif line.startswith("card-wait"):
            tag, vb, bit = line.split()
            assert tag == "card-wait" and vb.isdecimal() and bit == str(int(setting == "on"))
            assert not waits or int(vb) > waits[-1][1]
            waits.append((len(rows), int(vb)))
    assert len(rows) == 12501 and len(waits) == 12
    # The support-car scan and write must both have occurred.
    assert sum(10000 <= p < 10015 for p, _ in waits) == 5
    assert sum(10999 <= p < 11014 for p, _ in waits) == 1
    for p, vb in waits:
        assert 3 <= p <= len(rows)-3
        before, after = rows[p-3], rows[p+2]
        if verbose:
            print("device", setting, p, vb, before, after, flush=True)
        assert all(x < y for x, y in zip(before[2:5], after[2:5]))
        assert before[5:] == after[5:], "audio discontinuity"
    return rows, waits


def check_audio(out, setting):
    rows, waits = audio_rows(out, setting, verbose=True)
    line = next(x for x in out.splitlines() if x.startswith("card-audio 10000 "))
    for bad in ("", line+"\n"+line, line+" junk", line.replace("10000 ", "10001 ", 1)):
        with pytest.raises((ValueError, AssertionError)):
            audio_rows(out.replace(line, bad), setting)
    with pytest.raises(AssertionError):
        audio_rows("", setting)
    wait = next(x for x in out.splitlines() if x.startswith("card-wait "))
    for bad in ("", wait+"\n"+wait, wait+" junk", wait[:-1]+str(int(setting == "off"))):
        with pytest.raises((ValueError, AssertionError)):
            audio_rows(out.replace(wait, bad), setting)
    p = waits[-1][0]
    for col in range(2, 10):
        changed = rows[p+2].copy()
        changed[col] = rows[p-3][col] if col < 5 else changed[col]+1
        def record(row):
            return "card-audio " + " ".join(map(str, row))
        with pytest.raises(AssertionError):
            audio_rows(out.replace(record(rows[p+2]), record(changed)), setting)


@real
@pytest.mark.skipif(os.getenv("MML_CARD_WINDOW") != "1", reason="needs an SDL window")
def test_window_close(folder, monkeypatch):
    source = fc.seed(folder.name + ".mcd")
    images = []
    for closing in (False, True):
        name = "closing" if closing else "control"
        path = folder / (name + ".mcd")
        target = folder / (name + "-2.0.mcd")
        path.write_bytes(source)
        target.write_bytes(source)
        video = ["--no-audio"]
        if closing:
            monkeypatch.setenv("MML_CARD_CLOSE", "1")
            video = ["--window", "--renderer", "vulkan", "--jev-record", "--jev-log", folder / "close.jev"]
        out = fc.game([*video, "--trace-state", "--save-anywhere", "--card1", path,
                       "--frames", "7050", "--option", "game.fast_loading=on", *fc.CONTINUE,
                       *fc.press(6100, 60, ["START"] + ["DOWN"]*5 + ["CROSS"]),
                       *fc.press(6700, 150, ["CROSS"]*3)])
        rows = [line.split() for line in out.splitlines() if line.startswith("card-time ")]
        print(name, rows[-1], flush=True)
        assert rows[7015][7:9] == ["1.5.3", "1"] and path.read_bytes() == source
        if closing:
            assert len(rows) == 7016 and "card-close queued" in out and "pc_game: window closed" in out
        else:
            assert rows[-1][7] == "1.5.4" and rows[-1][-2] == "1"
        images.append(target.read_bytes())
    assert len(source) == len(images[0]) == 131072 and source != images[0]
    print("close whole old", images[1] == source, "whole new", images[1] == images[0], flush=True)
    assert images[1] in (source, images[0])
    for image in (source, images[0]):
        assert image[:-1] not in (source, images[0])


@pytest.mark.parametrize("setting", ["on", "off"])
def test_bad_trace(setting):
    row = "card-time 1 20120 15441 3.2 4 5.4 0.0.0 0 0 0 1 2 0"
    waits = [f"card-wait {p} {int(setting == 'on')}" for p in range(18)]
    fc.timeline("\n".join([row, *waits]), setting, 1)
    for bad in ([], [row, row], [row+" x"], [row.replace("20120", "junk")], [row.replace(" 1 ", " 2 ", 1)], [row.replace("3.2", "6.0")]):
        with pytest.raises(ValueError):
            fc.timeline("\n".join(bad + waits), setting, 1)
    for bad in ([], waits[:-1], waits[::-1], waits + waits[:1], ["card-wait 0 3", *waits[1:]]):
        with pytest.raises(ValueError):
            fc.timeline("\n".join([row, *bad]), setting, 1)


def test_failure(tmp_path, monkeypatch):
    monkeypatch.setattr(fc, "PROGRAM", "/bin/false")
    with pytest.raises(subprocess.CalledProcessError):
        fc.game([])
    monkeypatch.setattr(fc, "PROGRAM", tmp_path / "missing")
    with pytest.raises(FileNotFoundError):
        fc.game([])


def test_corruption(tmp_path):
    def run(setting):
        path = tmp_path / setting
        start = fc.Started(path)
        path.write_bytes(b"ab")
        return (fc.Side(setting, path.read_bytes(), Path(__file__), (setting,),
                        "card-wait 10 " + str(int(setting == "on")), path, start, expect=2),
                [["1", "2"]], [b"memory"])

    left = run("off")
    right = run("on")
    fc.compare(fc.Guard("test", "bytes"), "control", left, right)
    for which in (0, 1):
        for fault, msg in enumerate(("persisted card", "pass 1", "game RAM")):
            twins = [run("off"), run("on")]
            side, rows, dumps = twins[which]
            if fault == 0:
                side.data = b"ac"
            elif fault == 1:
                rows[0][1] = "3"
            else:
                dumps[0] = b"memorz"
            with pytest.raises(ValueError, match=msg):
                fc.compare(fc.Guard("test", "bytes"), "fault", *twins)


@real
def test_stop_at_write(folder):
    """End at the top of the write pass, or the next top before acknowledgement."""
    source = fc.seed(folder.name + ".mcd")
    after = {}
    for setting, end in (("on", 7015), ("off", 7016), ("on", 7016)):
        path = folder / f"{setting}{end}.mcd"
        path.write_bytes(source)
        out = fc.game(["--no-audio", "--trace-state", "--save-anywhere", "--card1", path,
                       "--frames", str(end), "--option", "game.fast_loading="+setting, *fc.CONTINUE,
                       *fc.press(6100, 60, ["START"] + ["DOWN"]*5 + ["CROSS"]),
                       *fc.press(6700, 150, ["CROSS"]*3)])
        rows = [line.split() for line in out.splitlines() if line.startswith("card-time ")]
        assert [int(r[1]) for r in rows] == list(range(1, end + 2))
        assert all(r[7] == "1.5.3" and int(r[8]) == 7017 - int(r[1]) and r[-1] == "0"
                   for r in rows[7001:7016])
        assert path.read_bytes() == source
        print("stop", setting, rows[-1], flush=True)
        if end == 7015:
            assert rows[-1][-2] == "0"
        else:
            assert rows[-1][7] == "1.5.4" and rows[-1][-2:] == ["1", "0"]
            after[setting] = path.with_name(path.stem + "-2.0.mcd").read_bytes()
    assert len(after["on"]) == 131072 and after["on"] == after["off"] and after["on"] != source


def test_messages():
    rows = [[None]*7 for _ in range(9000)]
    for start in (7002, 8802):
        for i in range(150):
            rows[start+i-1][5:] = ["1.5.3", str(15-i)] if i < 15 else ["1.5.4", "0"]
    fc.check_messages(rows)
    for ix, message in ((7001, "warning"), (8816, "result")):
        row = rows[ix]
        rows[ix] = [None]*7
        with pytest.raises(ValueError, match=message):
            fc.check_messages(rows)
        rows[ix] = row

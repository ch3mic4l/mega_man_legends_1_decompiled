"""Run with python tools/pc/vk_speed_plants.py in a clean code job."""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

import vk_speed as speed


def stat(busy):
    return (f"cpu {busy} 0 0 {400-busy} 0 0 0 0 0 0\n"
            f"cpu0 100 0 0 100 0 0 0 0 0 0\n"
            f"cpu1 {busy-100} 0 0 {300-busy} 0 0 0 0 0 0\n").encode()


def accounting():
    data = stat(100)
    for bad in (b"", data.splitlines(True)[0], data[:-1], data + data,
                data.replace(b"cpu0", b"cpu1"), data.replace(b"100", b"-1"),
                data.replace(b"100", b"x"), data.replace(b" 0 ", b" ")):
        try:
            speed.counters(io.BytesIO(bad), 2)
        except ValueError:
            continue
        raise AssertionError(bad)
    for fault in (FileNotFoundError(), PermissionError(), ValueError("partial")):
        with patch.object(speed, "machine", side_effect=fault):
            assert speed.snapshot() is None
    with patch.object(Path, "stat") as info:
        info.side_effect = [os.stat_result((0, 0, dev) + (0,)*7) for dev in (1, 2)]
        assert speed.snapshot() is None
    start = ((0,)*8, 1, 1, 0)
    end = ((100, 0, 0, 100, 0, 0, 0, 0), 1, 3, 1)
    with patch.object(os, "sysconf", return_value=100):
        for bad in (None, (end[0], 2, 3, 1), (end[0], 1, 1, 1),
                    (end[0], 1, 3, 0), (end[0], 1, 3, 2),
                    (end[0], 1, 6, 1), ((-1,)*8, 1, 3, 1)):
            assert speed.others(start, bad) is None
        assert speed.others(None, end) is None
        assert speed.others(start, end) == 0
    print("CPU inventory, mount, records, clock and child faults refused")


def table(busy, index=0, gpu=True, failure=None):
    # Two seconds on two CPUs, child uses 1 s. Increment just one side.
    samples = []
    for i in range(10):
        ticks = busy if i == index else 100
        samples.append(((0,)*8, 2, 1, 0))
        samples.append(None if ticks is None else
                       (*speed.counters(io.BytesIO(stat(ticks)), 2), 3, 1))

    def replay(argv, stdout, check):
        side = argv[1][5:]
        if side == failure:
            assert check
            raise subprocess.CalledProcessError(9, argv)
        for n in range(1, 9):
            print(f"V14 time-{side} N={n} device fixture", file=stdout)
            for name in "title stage street talk items parts options map shop".split():
                print("V14", side, name, n, *([1]*11), "1.000 2.000",
                      "3.000" if gpu else "unsupported", file=stdout)

    out = io.StringIO()
    speed.device = speed.supported = None
    with patch.object(speed, "snapshot", side_effect=samples), \
            patch.object(os, "sysconf", return_value=100), \
            patch.object(subprocess, "run", replay), contextlib.redirect_stdout(out):
        code = speed.main()
    lines = out.getvalue().splitlines()
    rows = [line for line in lines if line.startswith("V14 time ")]
    shared = busy is None or busy > 200
    assert len(rows) == 216 and code == int(shared)
    assert all(("SHARED: not a figure" in line) == shared for line in rows)
    assert all(("cannot tell if shared" in line) == (busy is None) for line in rows)
    count = 0 if shared else 216 if gpu else 144
    assert lines[-1] == f"V14 figures: {count} of 216 rows"
    print(index, rows[0], lines[-1], "exit", code)


def reverse(script):
    body = script[script.index("diagnostic()"):script.index("site_fault()")]
    body += script[script.index("diagnostic_controls()"):script.rindex("if [[ ${1-check}")]
    line = "SYNC-HAZARD-READ-AFTER-WRITE | vkCmdDraw(): Hazard command: vkCmdCopyImage,\n"
    for content, count in [(None, None), ("", 0), ("other\n", 0),
                           (line.replace("CopyImage", "Draw"), 0), (line, 1), (line*2, 2)]:
        if content is not None:
            Path("build/v14-pass_begin.log").write_text(content)
        run = subprocess.run(["bash", "-euc", body + "\ndiagnostic_controls"],
                             text=True, capture_output=True)
        assert (run.returncode == 0) == bool(count), run
        if count is not None:
            assert f"V14 reversed lines: {count}\n" in run.stdout
        print("reverse", count, "exit", run.returncode, run.stderr.strip())


def live(program):
    # The burner is a sibling of the table process, outside its RUSAGE_CHILDREN.
    stub = """#!/usr/bin/env python3
import sys, time
side = sys.argv[1][5:]
until = time.monotonic() + 0.6
while time.monotonic() < until:
    pass
for n in range(1, 9):
    print(f'V14 time-{side} N={n} device fixture')
    for name in 'title stage street talk items parts options map shop'.split():
        print('V14', side, name, n, *([1]*11), '1.000 2.000 3.000')
"""
    for side in ("base", "tip"):
        path = Path("build/v14-" + side)
        path.write_text(stub)
        path.chmod(0o700)
    for load in (False, True):
        burner = subprocess.Popen([sys.executable, "-c", "while True: pass"]) if load else None
        try:
            result = subprocess.run([sys.executable, program], capture_output=True,
                                    text=True, timeout=90)
        finally:
            if burner:
                burner.terminate()
                assert burner.wait() == -15
        lines = result.stdout.splitlines()
        rows = [line for line in lines if line.startswith("V14 time ")]
        assert len(rows) == 216, result.stderr
        assert result.returncode in (0, 1)
        assert all(("SHARED: not a figure" in row) == bool(result.returncode) for row in rows)
        if load:
            assert result.returncode == 1
        print("live sibling", load, rows[0], lines[-1], "exit", result.returncode)


if __name__ == "__main__":
    program = Path(speed.__file__).resolve()
    text = program.with_suffix(".sh").read_text()
    doc = Path("docs/commands/pc.md").read_text()
    assert "one mode per fresh job tree" in doc and "only within one container" in doc
    with tempfile.TemporaryDirectory() as root:
        os.chdir(root)
        Path("build").mkdir()
        accounting()
        for ticks in (100, 200, None):
            table(ticks)
        table(200, gpu=False)
        for position in range(10):
            table(201, position)
        for side in ("base", "tip"):
            try:
                table(100, failure=side)
            except subprocess.CalledProcessError as error:
                assert error.returncode == 9
                print(side, "exit 9 propagated")
            else:
                raise AssertionError(side)
        reverse(text)
        live(program)
    print("V14 plants PASS")

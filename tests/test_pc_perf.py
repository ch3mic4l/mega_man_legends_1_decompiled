"""Performance CSV accounting and the built game's opt-in output contract."""
import csv
import importlib.util
import os
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("perf_report", ROOT / "tools/pc/perf_report.py")
perf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(perf)


def log(tmp_path, rows):
    path = tmp_path / "perf.csv"
    with path.open("w", newline="") as f:
        out = csv.DictWriter(f, perf.FIELDS)
        out.writeheader()
        for n, extra in enumerate(rows, 1):
            out.writerow(dict.fromkeys(perf.FIELDS, 0) | {"vblank": n, "pass": n} | extra)
    return path


def test_quantiles_and_filter_count_events_at_selected_boundary(tmp_path):
    path = log(tmp_path, [
        {"interval_ns": 0, "underruns": 1},
        {"interval_ns": 10_000_000, "stage": 3, "window": 4, "underruns": 2},
        {"interval_ns": 20_000_000, "stage": 3, "window": 4, "underruns": 4},
        {"interval_ns": 90_000_000, "stage": 4, "window": 5, "underruns": 5},
    ])
    result = perf.summarize(path, first=2, last=3, stage=3, window=4)
    assert result["frames"] == 2
    assert result["ms"]["interval"] == {"p50": 10, "p95": 20, "p99": 20, "max": 20}
    assert result["events"]["underruns"] == 3
    assert result["cumulative_end"]["underruns"] == 4
    assert perf.summarize(path)["frames"] == 3  # exclude startup's absent interval


@pytest.mark.parametrize("rows,why", [
    ([{}, {"vblank": 1}], "counter went backwards"),
    ([{"stalls": 2}, {}], "counter went backwards"),
    ([{}, {"queued_frames": -1}], "negative measurement"),
    ([{}, {"interval_ns": "partial"}], "invalid integer"),
    ([{}], "no measured intervals"),
])
def test_bad_or_incomplete_log_fails(tmp_path, rows, why):
    with pytest.raises(ValueError, match=why):
        perf.summarize(log(tmp_path, rows))


def test_wrong_header_fails(tmp_path):
    path = tmp_path / "wrong.csv"
    path.write_text("pass,interval_ns\n1,10\n")
    assert perf.main([str(path)]) == 2


def test_cadence_queue_drift_and_reanchors(tmp_path):
    path = log(tmp_path, [{}, {"interval_ns": 15_000_000, "queued_frames": 3000},
                          {"interval_ns": 18_333_334, "queued_frames": 3100, "reanchors": 1}])
    result = perf.summarize(path)
    assert result["cadence"]["mean_hz"] == pytest.approx(60, rel=1e-6)
    assert result["cadence"]["below_15ms"] == 0
    assert result["cadence"]["reanchors"] == 1
    assert result["queue_drift_frames"] == 100
    # Archived pcperf1 logs lack the counter; absence must not claim zero re-anchors.
    lines = path.read_text().splitlines()
    path.write_text("\n".join(line.rsplit(",", 1)[0] for line in lines) + "\n")
    assert perf.summarize(path)["cadence"]["reanchors"] is None


@pytest.fixture
def game(tmp_path):
    program, disc = ROOT / "build/pc/pc_game", ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
    if not program.is_file() or not disc.is_file():
        pytest.skip("built game and local read-only CHD required")
    dest = ROOT / "build/pc/perftest"
    dest.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")

    def run(*args):
        return subprocess.run([str(program), "--chd", str(disc), "--no-card1", "--no-audio",
                               "--frames", "2", *map(str, args)], cwd=tmp_path, env=env,
                              capture_output=True, text=True, timeout=30)
    return run, dest


def test_window_and_headless_log_from_foreign_cwd(game):
    run, dest = game
    for flags in ([], ["--window"]):
        path = dest / "samples.csv"
        p = run(*flags, "--perf-log", path)
        assert p.returncode == 0, p.stderr
        result = perf.summarize(path)
        assert result["frames"] > 1 and result["ms"]["thread_cpu"]["max"] > 0
        assert result["device_frames"] == 0
        assert (result["ms"]["render_present"]["max"] > 0) == bool(flags)


def test_log_conflicts_refused_before_truncation(game):
    run, dest = game
    path = dest / "keep.csv"
    for flags in (["--dump-frame", "1", path], ["--audio-wav", path], ["--jev-log", path]):
        path.write_text("keep these bytes")
        p = run("--perf-log", path, *flags)
        assert p.returncode == 2, p.stderr
        assert path.read_text() == "keep these bytes"


def test_outside_and_linked_log_refused(game, tmp_path):
    run, dest = game
    outside = tmp_path / "keep.csv"
    outside.write_text("keep these bytes")
    link = dest / "linked.csv"
    link.unlink(missing_ok=True)
    link.symlink_to(outside)
    for path in (outside, link):
        p = run("--perf-log", path)
        assert p.returncode == 2, p.stderr
        assert outside.read_text() == "keep these bytes"
    link.unlink()

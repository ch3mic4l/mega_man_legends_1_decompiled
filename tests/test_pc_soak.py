"""Exercise soak input provenance and release verdict failures without a long run."""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('soak', ROOT / 'tools/pc/soak.py')
soak = importlib.util.module_from_spec(spec)
spec.loader.exec_module(soak)


def test_route_preserves_lane6_and_seed():
    text = soak.route_script(1500, 117)
    for line in (ROOT / 'config/pc_play_kattelox.press').read_text().splitlines():
        content = line.split('#')[0].strip()
        if content:
            assert content in text.splitlines()
    assert text == soak.route_script(1500, 117)
    assert text != soak.route_script(1500, 118)
    assert 'pass:35000 SELECT+START,150' in text
    assert 'pass:36235 START,6' in text


def test_menu_uses_game_save_load_and_idle():
    text = soak.menu_script(1200)
    source = (ROOT / 'config/pc_play_savepoint.press').read_text()
    assert text.startswith(source)
    assert 'pass:17000 SELECT+START,150' in text
    assert 'pass:35000 START,6' in text


def test_assess_catches_real_failures():
    samples = [{'rss_bytes':100, 'fds':7, 'elapsed_s':0, 'files':{}} for _ in range(20)]
    metrics = [dict(elapsed_s=i*60, mean_hz='60', stalls50='0', drift_ppm='0', underruns='0', dropped='0', heap_bytes='100') for i in range(20)]
    assert soak.assess(samples, metrics, 1200.1, 1200, 0) == []
    metrics[-1]['stalls50'] = '1'
    samples[-1] = {'rss_bytes':10*1024*1024, 'fds':8, 'elapsed_s':1200, 'files':{}}
    failures = soak.assess(samples, metrics, 1199, 1200, 2)
    assert 'presentation stalls >50 ms' in failures
    assert 'late RSS growth >8 MiB' in failures
    assert 'late fd growth' in failures
    assert 'ended before requested duration' in failures
    assert 'exit 2' in failures
    assert 'no frame measurements' in soak.assess([], [], 0, 1200, 2)


def test_measurement_slopes_and_budgets():
    rows = [dict(elapsed_s=t, value=2*t+100) for t in range(10)]
    result = soak.endpoints(rows, 'value')
    assert result == dict(start=100, end=118, per_hour=7200, late_per_hour=7200)
    samples = [dict(elapsed_s=0, rss_bytes=100, fds=7, files={'log':200*1024*1024})]
    metrics = [dict(elapsed_s=i*60, mean_hz=60, stalls50=0, drift_ppm=0, underruns=0, dropped=0, heap_bytes=v)
               for i, v in enumerate((1, 1, 1, 20*1024*1024))]
    failures = soak.assess(samples, metrics, 240, 240, 0)
    assert 'late allocated heap growth >8 MiB' in failures
    assert 'output file exceeds 128 MiB budget' in failures
    assert 'missing process telemetry' in failures


def test_rate_catches_slow_leak_below_endpoint_budget():
    samples = [dict(elapsed_s=i*60, rss_bytes=i*100000, fds=7, files={}) for i in range(20)]
    metrics = [dict(elapsed_s=i*60, mean_hz=60, stalls50=0, drift_ppm=0,
                    underruns=0, dropped=0, heap_bytes=i*100000) for i in range(20)]
    failures = soak.assess(samples, metrics, 1200, 1200, 0)
    assert 'late RSS slope >4 MiB/h' in failures
    assert 'late allocated heap slope >4 MiB/h' in failures
    assert 'late RSS growth >8 MiB' not in failures


def test_output_confined_before_creating_files(tmp_path, monkeypatch):
    import pytest
    import sys
    out = tmp_path / 'outside'
    monkeypatch.setattr(sys, 'argv', ['soak', '--mode', 'route', '--out', str(out), '--disc', __file__])
    with pytest.raises(SystemExit, match='2'):
        soak.main()
    assert not out.exists()


def test_coverage_rejects_frozen_route_and_missing_save(tmp_path):
    # The observed inactive prompt still changed its question/selection fields.
    (tmp_path / 'game.jev').write_text(''.join(
        f'S pass={p} cd=209 stage=0 hp=0 ask={ask} sel={sel} rand_calls=1016517\n'
        for p, ask, sel in ((1800, 4, 1), (3600, 0, 0), (5400, 4, 0))))
    facts, failures = soak.coverage(tmp_path, 'route')
    assert facts['unchanged_tail_passes'] == 3600
    assert failures
    path = tmp_path / 'xdg/data/mml-pc/card1.mcd'
    path.parent.mkdir(parents=True)
    card = bytearray(131072)
    path.write_bytes(card)
    assert soak.coverage(tmp_path, 'menu')[1]
    card[256] = 0x51
    card[266:286] = b'BASLUS-00603-DASH01'.ljust(20, b'\0')
    path.write_bytes(card)
    assert soak.coverage(tmp_path, 'menu')[1] == []

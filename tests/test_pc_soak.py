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
    assert 'pass:42235 START,6' in text


def test_menu_uses_game_save_load_and_idle():
    text = soak.menu_script(1200)
    source = (ROOT / 'config/pc_play_savepoint.press').read_text()
    assert text.startswith(source)
    assert 'pass:17000 SELECT+START,150' in text
    assert 'pass:35000 START,6' in text


def test_assess_catches_real_failures():
    samples = [{'rss_bytes':100, 'fds':7} for _ in range(20)]
    metrics = [dict(mean_hz='60', stalls50='0', drift_ppm='0', underruns='0', dropped='0') for _ in range(20)]
    assert soak.assess(samples, metrics, 1200.1, 1200, 0) == []
    metrics[-1]['stalls50'] = '1'
    samples[-1] = {'rss_bytes':10*1024*1024, 'fds':8}
    failures = soak.assess(samples, metrics, 1199, 1200, 2)
    assert 'presentation stalls >50 ms' in failures
    assert 'late RSS growth >8 MiB' in failures
    assert 'late fd growth' in failures
    assert 'ended before requested duration' in failures
    assert 'exit 2' in failures
    assert 'no frame measurements' in soak.assess([], [], 0, 1200, 2)

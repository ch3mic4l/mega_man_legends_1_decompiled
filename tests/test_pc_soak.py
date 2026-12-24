"""Exercise soak input provenance and release verdict failures without a long run."""
import importlib.util
import os
from pathlib import Path
import time
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('soak', ROOT / 'tools/pc/soak.py')
soak = importlib.util.module_from_spec(spec)
spec.loader.exec_module(soak)


def test_optional_kernel_telemetry(tmp_path):
    assert soak.optional_text(tmp_path/'missing') == 'unavailable'
    present = tmp_path/'present'
    present.write_text('max 100000\n')
    assert soak.optional_text(present) == 'max 100000\n'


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



def test_controller_provenance_and_timeout(tmp_path):
    control = soak.Controller('route', ROOT, tmp_path, timeout_passes=10)
    import soak_control as sc
    assert control.route == [a for a in sc.presses(ROOT/'config/pc_play_kattelox.press') if a[1][0] <= 3600]
    assert control.menu == sc.presses(ROOT/'config/pc_play_savepoint.press')
    assert control.step({'pass':11}) is None
    assert 'timeout in boot' in control.failure
    control.close()


def test_route_queues_exact_future_passes(tmp_path):
    c = soak.Controller('route', ROOT, tmp_path)
    assert c.step(state(203)) == (0, 0)
    assert c.scheduled == [(a[1][0], a[2], a[3]) for a in c.route]
    assert c.step(state(c.route[0][1][0])) == (0, 0)
    assert len(c.pending) == len(c.route)-1
    c.close()


def card_bytes(payload=0):
    import soak_control as sc
    card = bytearray(131072)
    card[:2] = b'MC'
    entry = memoryview(card)[256:384]
    entry[0] = 0x51
    entry[4:8] = (8192).to_bytes(4, 'little')
    entry[8:10] = b'\xff\xff'
    entry[10:30] = b'BASLUS-00603-DASH01'.ljust(20,b'\0')
    image = bytearray(sc.savesum_check.IMAGE)
    image[0] = payload
    card[16384:16384+len(image)] = sc.savesum_check.seal(image)
    for k in range(16):
        value = 0
        for b in card[k*128:k*128+127]: value ^= b
        card[k*128+127] = value
    return card


def state(p, **changes):
    s = dict(main=3, step=2, win=20, cd=6, since=8, stage=1, hp=80,
             screen=0, x=0, z=0, msg=0, ask=0)
    s['pass'] = p
    s.update(changes)
    return s


def test_saved_entry_changes_and_corruption(tmp_path):
    import soak_control as sc
    path = tmp_path/'card'
    card = card_bytes()
    path.write_bytes(card)
    first = sc.saved_card(path)
    assert first
    card[-1] = 1  # Another block's bytes do not count as a changed DASH01.
    path.write_bytes(card)
    assert sc.saved_card(path) == first
    path.write_bytes(card_bytes(1))
    assert sc.saved_card(path) != first
    card[16384] ^= 1
    path.write_bytes(card)
    assert sc.saved_card(path) is None
    card = card_bytes()
    card[256+127] ^= 1
    path.write_bytes(card)
    assert sc.saved_card(path) is None


def test_menu_waits_for_save_and_support_exit(tmp_path):
    import soak_control as sc
    c = sc.Controller('menu', ROOT, tmp_path)
    assert c.step(state(1, main=0)) == (0,0)
    c.step(state(203))
    c.pending = []
    c.step(state(5000, stage=3, win=22))
    c.step(state(7000, stage=3, win=22, main=5))
    c.step(state(11040, stage=3, win=22, main=5))
    assert c.phase == 'support' and c.cycles == 0
    path = tmp_path/'xdg/data/mml-pc/card1-2.0.mcd'
    path.parent.mkdir(parents=True)
    path.write_bytes(card_bytes())
    c.digest = sc.saved_card(path)
    c.step(state(11070, stage=3, win=22, main=5))
    assert c.phase == 'saved'
    c.step(state(12000, stage=3, win=22, main=3))
    assert c.phase == 'reset' and c.cycles == 0
    c.step(state(15000))
    c.step(state(19000, win=26, stage=7))
    c.step(state(22000))
    assert c.cycles == 1
    c.close()
    assert soak.coverage(tmp_path,'menu',1)[1] == []
    assert soak.coverage(tmp_path,'menu',2)[1]


@pytest.mark.parametrize('given, played, seen', [(0, 1, 1), (None, 1, 1), (0, None, None)])
def test_the_sampler_looks_at_the_card_the_game_saves_to(tmp_path, monkeypatch, given, played, seen):
    """2.0 saves beside the seed (card1-2.0.mcd) and never into it: a save in the seed's file alone is no save."""
    import soak_control as sc
    data = tmp_path/'xdg/data/mml-pc'
    data.mkdir(parents=True)
    want = {}
    for name, payload in (('card1.mcd', given), ('card1-2.0.mcd', played)):
        if payload is not None:
            (data/name).write_bytes(card_bytes(payload))
            want[payload] = sc.saved_card(data/name)
    monkeypatch.setattr(soak, 'snapshot', lambda *_: {})
    sent = []

    class Twice:                                            # the stop event: two passes of the sampler's loop
        n = 0
        def is_set(self):
            return self.n == 2
        def wait(self, _):
            self.n += 1
    soak.sample_process(os.getpid(), os.getpid(), tmp_path, time.monotonic(), Twice(),
                        SimpleNamespace(send=lambda b: sent.append(b.decode()), close=lambda: None))
    assert sent == ([want[seen]] if seen is not None else [])
    assert len(set(want.values())) == len(want)


def test_route_cannot_count_frozen_gameplay(tmp_path):
    c = soak.Controller('route', ROOT, tmp_path)
    c.step(state(203))
    c.pending = []
    for p in range(1000,1200):
        c.step(state(p, stage=0, win=19))
    assert c.phase == 'active' and c.cycles == 0
    for p in range(1200,1220):
        c.step(state(p, stage=0, win=19, x=(p-1200)*40))
    assert c.phase == 'reset'
    c.close()


def test_observer_exclusive_cpu_and_offcpu(tmp_path):
    import subprocess
    binary = tmp_path/'observer'
    subprocess.run(['gcc','-std=gnu17','-O2','-DVERSION_PC','-funsigned-char',
        '-ffunction-sections','-fdata-sections','-Iinclude','-Isrc/pc/sdl',
        '-Isrc/pc/runtime','-Isrc/pc/game','-Isrc/pc/cd','tests/pc_soak_observer.c',
        '-Wl,--gc-sections','-Wl,--wrap=read','-o',str(binary)], cwd=ROOT, check=True)
    subprocess.run([str(binary)],check=True)


def test_reply_loop_has_no_scans_and_step_uses_cached_digest(tmp_path, monkeypatch):
    import inspect
    import soak_control as sc
    # Guard against reintroducing the measured sampler-on-reply-path regression.
    source = inspect.getsource(soak.control_loop)
    assert 'snapshot(' not in source and 'saved_card(' not in source
    c = sc.Controller('menu', ROOT, tmp_path)
    c.phase = 'support'
    monkeypatch.setattr(sc, 'saved_card', lambda *_: (_ for _ in ()).throw(AssertionError('inline card read')))
    c.digest = 'validated by sampler'
    c.step(state(30, main=5))
    assert c.phase == 'saved'
    c.close()

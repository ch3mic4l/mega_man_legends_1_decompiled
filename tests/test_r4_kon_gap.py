"""Synthetic clocks only: boundary crossing, half-register routing and refusal controls."""
import importlib.util
from pathlib import Path
import struct
import sys

import pytest

SPEC = importlib.util.spec_from_file_location('r4_kon_gap', Path(__file__).resolve().parents[1] / 'tools/pc/r4_kon_gap.py')
r = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = r
SPEC.loader.exec_module(r)


def store(sample, phase, reg, value):
    return r.Store(1000 + sample * 768 + phase, sample, phase, 0x80000000, reg, 0, value)


@pytest.mark.parametrize('phase,cross', [(646, 0), (647, 1), (767, 1)])
def test_boundary_and_latch(phase, cross):
    # EON is set 121 cycles after KON. Exact equality has already rendered
    # the first voice frame: the old zero bit wins, not the later store.
    k = store(0, phase, 0xd88, 1)
    e = store(cross, (phase + 121) % 768, 0xd98, 1)
    wet = struct.pack('<6I', 0 if cross else 1, 0, 0x80, 0, 0, 0) * 2
    rows = r.measure([k, e], [(0, 0)], wet, 0)
    assert rows[0][2].cycle - k.cycle == 121
    assert rows[0][-1] is (not bool(cross))
    assert '121 / ' + str(cross) in r.table(rows)


def test_high_half_and_disabled_control():
    wet = struct.pack('<6I', 0, 2, 0, 0, 0, 0)
    rows = r.measure([store(0, 1, 0xd8a, 2), store(0, 122, 0xd9a, 2)], [(0, 17)], wet, 0)
    assert rows[0][-1] is False
    assert 'none in tick' in r.table(rows)


def test_capture_end_is_explicit():
    rows = r.measure([store(0, 1, 0xd8a, 2)], [(0, 17)], bytes(24), 0)
    assert 'none before capture ends' in r.table(rows)


def test_missing_middle_eon_refused():
    with pytest.raises(ValueError, match='missing following EON'):
        r.measure([store(0, 1, 0xd88, 1), store(1, 1, 0xd88, 2)], [(0, 0)], bytes(48), 0)


@pytest.mark.parametrize('text', [
    'spu-store: garbage',
    'spu-store: cycle=1000 sample=0 phase=768 pc=0x8000 reg=0xd88 old=0 value=1',
    'spu-store: cycle=1000 sample=0 phase=0 pc=0x8000 reg=0xd88 old=0 value=1\n'
    'spu-store: cycle=1002 sample=0 phase=1 pc=0x8000 reg=0xd98 old=0 value=1',
])
def test_bad_clock_refused(text):
    with pytest.raises(ValueError):
        r.parse(text + '\nspu-key: sample=0 voice=0 start=0\nspu-wav: complete frames=1')


def test_partial_tap_and_unpaired_key_refused():
    for wet, keys in [(bytes(23), [(0, 0)]), (bytes(24), [(0, 1)])]:
        with pytest.raises(ValueError):
            r.measure([store(0, 1, 0xd88, 1)], keys, wet, 0)


def test_completion_clock_and_duplicate_refused():
    text = ('spu-wav: begin cycle=1000 rate=44100\n'
            'spu-store: cycle=1001 sample=0 phase=1 pc=0x8000 reg=0xd88 old=0 value=1\n'
            'spu-key: sample=0 voice=0 start=0\n'
            'spu-wav: complete frames=1 rate=44100 cycle=1768 cd_frames=0 cd_used=0 cd_max_depth=0\n')
    assert len(r.parse(text)[0]) == 1
    for bad in (text + text, text.replace('frames=1 rate', 'frames=2 rate')):
        with pytest.raises(ValueError):
            r.parse(bad)


def test_recorder_observes_without_mutating_and_is_opt_in(tmp_path):
    import subprocess
    patch = (Path(__file__).resolve().parents[1] / 'tools/redux-patches/0005-spu-store-clock.patch').read_text()
    added = '\n'.join(line[1:] for line in patch.splitlines() if line.startswith('+') and not line.startswith('+++'))
    source = r"""
#include <cstdint>
#include <cstdio>
#include <cstdlib>
struct Regs { uint64_t cycle; uint32_t pc; };
struct Cpu { Regs m_regs; };
struct Emulator { Cpu *m_cpu; };
Cpu cpu = {{1001, 0x80001234}};
Emulator emulator = {&cpu};
Emulator *g_emulator = &emulator;
struct Recorder {
    bool m_capture = true;
    unsigned m_captureFrames = 0;
    uint64_t m_captureCycle = 1000;
    uint16_t regArea[512] = {};
    void record(uint32_t reg, uint16_t val) {
ADDED
    }
};
int main() {
    Recorder r;
    r.regArea[(0xd98-0xc00)/2] = 7;
    unsetenv("MML_REDUX_SPU_STORES");
    r.record(0xd98, 15);
    setenv("MML_REDUX_SPU_STORES", "1", 1);
    r.record(0xd98, 15);
    cpu.m_regs.cycle = 1768;
    r.m_captureCycle = 1768;
    r.m_captureFrames = 1;
    r.record(0xd98, 15);
    r.record(0xd90, 0); // other register excluded
    r.m_capture = false;
    r.record(0xd98, 15);
    return !(r.regArea[(0xd98-0xc00)/2] == 7 && r.m_captureCycle == 1768 && r.m_captureFrames == 1);
}
""".replace('ADDED', added)
    src, exe = tmp_path / 'recorder.cc', tmp_path / 'recorder'
    src.write_text(source)
    subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', str(src), '-o', str(exe)], check=True)
    result = subprocess.run([str(exe)], capture_output=True, text=True, check=True)
    assert result.stdout == ''
    assert result.stderr.splitlines() == [
        'spu-store: cycle=1001 sample=0 phase=1 pc=0x80001234 reg=0xd98 old=7 value=15',
        'spu-store: cycle=1768 sample=1 phase=0 pc=0x80001234 reg=0xd98 old=7 value=15',
    ]


def test_wrong_first_frame_eon_refused():
    with pytest.raises(ValueError, match='disagrees with store boundary'):
        r.measure([store(0, 647, 0xd88, 1), store(1, 0, 0xd98, 1)], [(0, 0)],
                  struct.pack('<6I', 1, 0, 0x80, 0, 0, 0) * 2, 0)

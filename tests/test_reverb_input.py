"""Invented capture-format controls; no reference DSP or game data."""
from pathlib import Path
import struct
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/pc'))
import reverb_input as probe


@pytest.fixture
def capture(tmp_path):
    (tmp_path/'input').write_bytes(struct.pack('<4i', 7, -9, 0, 1))
    rows = [bytes(472)+struct.pack('<BI', (17+i) & 1, 17+i) for i in range(2)]
    (tmp_path/'before.history').write_bytes(b''.join(rows))
    for name, size in dict(unit=168, ram=524288, **probe.OBJECTS).items():
        (tmp_path/name).write_bytes(bytes(size))
    (tmp_path/'altLeftTick').write_bytes(b'\x01')
    (tmp_path/'callCount').write_bytes(struct.pack('<I', 17))
    return tmp_path


def test_complete_capture(capture):
    probe.validate_capture(capture, 17, 2)


@pytest.mark.parametrize('file,change', [
    ('input', lambda data: data[:-1]),
    ('input', lambda data: data+b'x'),
    ('before.history', lambda data: data[:-1]),
    ('before.history', lambda data: data+b'x'),
    ('before.history', lambda data: data[:472]+b'\x02'+data[473:]),
    ('before.history', lambda data: data[:472]+b'\x00'+data[473:]),
    ('before.history', lambda data: data[:949]+b'\x01'+data[950:]),
    ('before.history', lambda data: data[:473]+struct.pack('<I', 16)+data[477:]),
    ('before.history', lambda data: data[:950]+struct.pack('<I', 17)),
    ('unit', lambda data: data[:-1]),
    ('ram', lambda data: data+b'x'),
    ('h44L', lambda data: data[:-1]),
    ('callCount', lambda data: data[:-1]),
    ('callCount', lambda data: struct.pack('<I', 16)),
    ('h44R', lambda data: b'\x01'+data[1:]),
])
def test_partial_or_nonsequential_capture_rejected(capture, file, change):
    path = capture/file
    path.write_bytes(change(path.read_bytes()))
    with pytest.raises(ValueError):
        probe.validate_capture(capture, 17, 2)


def test_missing_seed_rejected(capture):
    (capture/'altLeftTick').unlink()
    with pytest.raises(OSError):
        probe.validate_capture(capture, 17, 2)

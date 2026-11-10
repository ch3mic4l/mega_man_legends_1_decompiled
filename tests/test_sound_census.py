"""tools/sound_census.py --join (D9 S16): the hook formula, the event trace of `score`, and the play window on the same three
synthetic sequences `pc_sndtest`'s test_census_synthetic plays through the C library (src/pc/sndtest/sndtest.c), so the Python
expectation and the native census agree on hand-derived numbers. No game data."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import sound_census as sc  # noqa: E402

# resolution 60 and tempo 1,000,000: one score tick per hook
SEQ0 = bytes([0, 0x90, 60, 127, 2, 60, 0, 2, 0xFF, 0x2F, 0])
SEQ1 = bytes([0, 0xB0, 99, 20, 0, 6, 127, 0, 0x90, 60, 127, 2, 60, 0, 2, 0xB0, 99, 30, 0, 0xFF, 0x2F, 0])
SEQ2 = bytes([0, 0xB2, 99, 20, 0, 0xB0, 6, 127, 0, 0x90, 61, 127, 2, 0xB0, 99, 30, 2, 0xFF, 0x2F, 0])


def walk(data):
    trace = []
    result = sc.score(data, 0, len(data), trace)
    return result, trace


def test_hook():
    assert sc.hook(0, 1000000, 60) == 1             # a play's zero-delta events run on the first hook
    assert sc.hook(4, 1000000, 60) == 4
    assert sc.hook(1, 400000, 48) == 1             # 0.5 hook rounds up
    assert sc.hook(8882, 400000, 48) == 4441       # m_op01b.sep sequence 0's EOT tick: 74.0 s (docs/sound-d9-plan.md)
    assert sc.hook(8883, 400000, 48) == 4442


def test_trace_leaves_the_counts_alone():
    for data in (SEQ0, SEQ1, SEQ2):
        assert sc.score(data, 0, len(data)) == walk(data)[0]


def test_trace_events():
    _, trace = walk(SEQ1)
    assert trace == [(0, 0xB0, (99, 20)), (0, 0xB0, (6, 127)), (0, 0x90, (60, 127)), (2, 0x90, (60, 0)),
                     (4, 0xB0, (99, 30)), (4, 255, (47,))]


@pytest.mark.parametrize("data, want", [
    (SEQ0, ("eot", 0, 4, 3, 1)),                   # to EOT at hook 4
    (SEQ1, ("loop", 4, 8, 9, 3)),                  # rewinds at 4 and 8; each rewind's zero-delta note on in its hook
    (SEQ2, ("eot", 0, 4, 5, 1)),                   # the count on channel 0, the loop opened on channel 2: no rewind
])
def test_window(data, want):
    _, trace = walk(data)
    assert sc.window(trace, 1000000, 60) == want


def test_window_finite_count():
    # CC6 2: two rewinds allowed; the window stops at the second (hook 8) like an infinite loop
    data = bytearray(SEQ1)
    data[6] = 2
    assert sc.window(walk(bytes(data))[1], 1000000, 60) == ("loop", 4, 8, 9, 3)
    # CC6 1: one rewind, then the loop end passes and the score ends at EOT (the second pass reaches tick 8)
    data[6] = 1
    assert sc.window(walk(bytes(data))[1], 1000000, 60) == ("eot", 4, 8, 9, 2)
    # CC6 0: no loop at all
    data[6] = 0
    assert sc.window(walk(bytes(data))[1], 1000000, 60) == ("eot", 0, 4, 6, 1)


def test_window_zero_time_infinite_loop():
    # CC99 20, CC6 127 and CC99 30 all at tick 0: every rewind lands on the same score time, so no hook ever passes the
    # second rewind's; the window refuses it as invalid input instead of looping forever (review m7-sndcensus2 r1, P2)
    data = bytes([0, 0xB0, 99, 20, 0, 6, 127, 0, 99, 30, 0, 0xFF, 0x2F, 0])
    _, trace = walk(data)
    assert trace == [(0, 0xB0, (99, 20)), (0, 0xB0, (6, 127)), (0, 0xB0, (99, 30)), (0, 255, (47,))]
    with pytest.raises(ValueError, match="zero-time infinite loop"):
        sc.window(trace, 1000000, 60)
    # the same loop with a finite count ends: two rewinds in hook 1, then the count runs out and EOT comes in that hook
    finite = bytearray(data)
    finite[6] = 2
    assert sc.window(walk(bytes(finite))[1], 1000000, 60) == ("eot", 1, 1, 6, 0)


def test_join_needs_the_archives(tmp_path):
    with pytest.raises(ValueError):
        sc.join(tmp_path)


def test_usage():
    assert sc.main(["--bogus"]) == 2

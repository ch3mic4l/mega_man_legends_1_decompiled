"""tools/pc/seq_build.py: the synthetic SEQ builder (m7-sndprobe2) round-trips and refuses malformed input."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import seq_build as sb  # noqa: E402


@pytest.mark.parametrize("n,enc", [(0, b"\x00"), (0x7F, b"\x7f"), (0x80, b"\x81\x00"), (240, b"\x81\x70"),
                                   (0x3FFF, b"\xff\x7f"), (0x4000, b"\x81\x80\x00"), ((1 << 28) - 1, b"\xff\xff\xff\x7f")])
def test_vlq_round_trip(n, enc):
    assert sb.vlq(n) == enc
    assert sb.read_vlq(enc + b"\x00", 0) == (n, len(enc))


def test_vlq_limits():
    with pytest.raises(ValueError):
        sb.vlq(1 << 28)
    with pytest.raises(ValueError):
        sb.vlq(-1)
    with pytest.raises(ValueError):
        sb.read_vlq(b"\x81\x81\x81\x81\x00", 0)
    with pytest.raises(ValueError):
        sb.read_vlq(b"\x81", 0)


def test_fixture_seq_bytes_and_round_trip():
    seq = sb.build_fixture_seq()
    data = sb.build(seq)
    assert len(data) == 39
    assert data[:4] == b"pQES" and data[4:8] == b"\x00\x00\x00\x01"
    assert data[8:10] == (480).to_bytes(2, "big") and data[10:13] == (500000).to_bytes(3, "big")
    assert data.endswith(sb.END_OF_TRACK)
    back = sb.parse(data)
    assert (back.resolution, back.tempo, back.rhythm) == (480, 500000, (4, 2))
    assert back.events == seq.events
    assert sb.build(back) == data
    assert sb.ticks(back) == 2 * 240 + 2 * 240


def test_fixture_seq_shape():
    ev = sb.parse(sb.build(sb.build_fixture_seq(notes=3, length=100, gap=50, note=64, velocity=90, program=5))).events
    assert ev[0] == sb.Event(0, "program", 0, 5)
    ons = [e for e in ev if e.kind == "note_on"]
    assert [(e.delta, e.a, e.b) for e in ons] == [(0, 64, 90), (100, 64, 0), (50, 64, 90), (100, 64, 0), (50, 64, 90),
                                                 (100, 64, 0)]
    assert ev[-1] == sb.Event(50, "end")
    with pytest.raises(ValueError):
        sb.build_fixture_seq(notes=0)


def test_running_status_off_and_other_events():
    seq = sb.Seq(resolution=96, tempo=600000, rhythm=(3, 2), events=[
        sb.Event(0, "program", 1, 7), sb.Event(0, "control", 1, sb.LOOP_CC, sb.LOOP_START), sb.Event(10, "tempo", a=400000),
        sb.Event(0, "note_on", 1, 60, 80), sb.Event(20, "note_off", 1, 60, 0), sb.Event(0, "control", 1, sb.LOOP_CC, sb.LOOP_END),
        sb.Event(5, "end")])
    with_rs, without = sb.build(seq), sb.build(seq, running_status=False)
    assert len(without) >= len(with_rs)
    for data in (with_rs, without):
        back = sb.parse(data)
        assert back.events == seq.events and back.rhythm == (3, 2)


def test_data_offsets():
    data = sb.build(sb.build_fixture_seq())
    off = sb.data_offsets(data)
    assert off == {"program": [17], "note": [20, 24, 28, 32], "velocity": [21, 25, 29, 33]}
    assert data[17] == 0 and all(data[o] == 60 for o in off["note"])
    assert [data[o] for o in off["velocity"]] == [100, 0, 100, 0]


@pytest.mark.parametrize("mutate,msg", [
    (lambda d: d[:10], "too short"),
    (lambda d: b"MIDI" + d[4:], "magic"),
    (lambda d: d[:7] + b"\x02" + d[8:], "version"),
    (lambda d: d[:-3] + b"\xff\x01\x00", "meta"),
    (lambda d: d + b"\x00", "after the end"),
    (lambda d: d[:15] + b"\x00\x40" + d[16:], "running status"),
    (lambda d: d[:15] + b"\x00\xa0" + d[17:], "unsupported"),
])
def test_parse_errors(mutate, msg):
    with pytest.raises(ValueError, match=msg):
        sb.parse(mutate(sb.build(sb.build_fixture_seq())))


def test_build_errors():
    with pytest.raises(ValueError):
        sb.build(sb.Seq(events=[sb.Event(0, "note_on", 0, 60, 100)]))
    with pytest.raises(ValueError):
        sb.build(sb.Seq(events=[sb.Event(0, "end"), sb.Event(0, "end")]))
    with pytest.raises(ValueError):
        sb.build(sb.Seq(events=[sb.Event(0, "note_on", 16, 60, 100), sb.Event(0, "end")]))
    with pytest.raises(ValueError):
        sb.build(sb.Seq(events=[sb.Event(0, "note_on", 0, 128, 100), sb.Event(0, "end")]))
    with pytest.raises(ValueError):
        sb.build(sb.Seq(tempo=0, events=[sb.Event(0, "end")]))


def test_main_writes_under_build_only(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(sb, "ROOT", tmp_path)
    (tmp_path / "build").mkdir()
    assert sb.main(["--out", str(tmp_path / "build" / "x" / "f.seq")]) == 0
    assert (tmp_path / "build" / "x" / "f.seq").read_bytes() == sb.build(sb.build_fixture_seq())
    assert sb.main(["--out", str(tmp_path / "elsewhere.seq")]) == 2
    assert not (tmp_path / "elsewhere.seq").exists()
    (tmp_path / "build" / "link.seq").symlink_to(tmp_path / "target")
    assert sb.main(["--out", str(tmp_path / "build" / "link.seq")]) == 2
    assert sb.main(["--out", str(tmp_path / "build" / "y.seq"), "--notes", "0"]) == 2
    assert not (tmp_path / "target").exists()


def test_main_refuses_hard_link_and_keeps_both_names(tmp_path, monkeypatch, capsys):
    # A second name outside build/ must not be truncated through the build/ name (the probe's one-link rule).
    monkeypatch.setattr(sb, "ROOT", tmp_path)
    (tmp_path / "build").mkdir()
    outside = tmp_path / "outside.txt"
    outside.write_bytes(b"keep me")
    inside = tmp_path / "build" / "f.seq"
    inside.hardlink_to(outside)
    assert sb.main(["--out", str(inside)]) == 2
    assert "hard links" in capsys.readouterr().err
    assert outside.read_bytes() == b"keep me" and inside.read_bytes() == b"keep me"


def test_main_refuses_directory_and_checks_descriptor(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(sb, "ROOT", tmp_path)
    (tmp_path / "build" / "d.seq").mkdir(parents=True)
    assert sb.main(["--out", str(tmp_path / "build" / "d.seq")]) == 2
    # With the path check skipped, the descriptor writer still refuses the second name (exit 2, both names unchanged).
    import buildpath
    outside = tmp_path / "outside.txt"
    outside.write_bytes(b"keep me")
    inside = tmp_path / "build" / "g.seq"
    inside.hardlink_to(outside)
    monkeypatch.setattr(buildpath, "check_output_file", lambda *a, **k: None)
    assert sb.main(["--out", str(inside)]) == 2
    assert "one hard link" in capsys.readouterr().err
    assert outside.read_bytes() == b"keep me" and inside.read_bytes() == b"keep me"


def test_notes_seq_orders_releases_before_key_ons_and_round_trips():
    seq = sb.build_notes_seq([(0, 1, 60, 16, 100), (16, 0, 62, 16, 90), (16, 1, 64, 8, 100)], {0: 1, 1: 2}, tail=5)
    got = [(e.delta, e.kind, e.channel, e.a, e.b) for e in sb.parse(sb.build(seq)).events]
    assert got == [(0, "program", 0, 1, 0), (0, "program", 1, 2, 0), (0, "note_on", 1, 60, 100), (16, "note_on", 1, 60, 0),
                   (0, "note_on", 0, 62, 90), (0, "note_on", 1, 64, 100), (8, "note_on", 1, 64, 0), (8, "note_on", 0, 62, 0),
                   (5, "end", 0, 0, 0)]


@pytest.mark.parametrize("notes,programs", [([], {0: 0}), ([(0, 0, 60, 0, 100)], {0: 0}), ([(0, 0, 60, 1, 0)], {0: 0}),
                                            ([(-1, 0, 60, 1, 100)], {0: 0}), ([(0, 1, 60, 1, 100)], {0: 0})])
def test_notes_seq_refuses(notes, programs):
    with pytest.raises(ValueError):
        sb.build_notes_seq(notes, programs)


def test_bend_events_round_trip_as_14_bit_values():
    seq = sb.Seq(events=[sb.Event(0, "bend", 3, 0x0000), sb.Event(4, "bend", 3, 0x2000), sb.Event(4, "bend", 3, 0x3FFF),
                         sb.Event(0, "end")])
    data = sb.build(seq)
    assert data[15:] == b"\x00\xe3\x00\x00\x04\x00\x40\x04\x7f\x7f\x00\xff\x2f\x00"   # running status, LSB first
    assert [(e.kind, e.channel, e.a) for e in sb.parse(data).events[:-1]] == [("bend", 3, 0), ("bend", 3, 0x2000),
                                                                               ("bend", 3, 0x3FFF)]
    with pytest.raises(ValueError, match="bend value"):
        sb.build(sb.Seq(events=[sb.Event(0, "bend", 0, 0x4000), sb.Event(0, "end")]))


def test_build_timed_seq_orders_by_tick_and_keeps_the_list_order_at_one_tick():
    seq = sb.build_timed_seq([(32, "note_on", 0, 60, 0), (0, "control", 0, 10, 0), (0, "note_on", 0, 60, 100),
                              (16, "bend", 1, 0x3FFF, 0)], {0: 1, 1: 2}, tail=8)
    got = [(e.delta, e.kind, e.channel, e.a, e.b) for e in seq.events]
    assert got == [(0, "program", 0, 1, 0), (0, "program", 1, 2, 0), (0, "control", 0, 10, 0), (0, "note_on", 0, 60, 100),
                   (16, "bend", 1, 0x3FFF, 0), (16, "note_on", 0, 60, 0), (8, "end", 0, 0, 0)]
    assert sb.parse(sb.build(seq)).events[-2].kind == "note_on"
    with pytest.raises(ValueError, match="no program"):
        sb.build_timed_seq([(0, "note_on", 5, 60, 100)], {0: 1})
    with pytest.raises(ValueError, match="bad event"):
        sb.build_timed_seq([(0, "tempo", 0, 1, 0)], {0: 1})

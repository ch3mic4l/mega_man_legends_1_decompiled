#!/usr/bin/env python3
"""Build and parse synthetic SEQ files from the public format (docs/sound-d9-study.md, "Fixture observations"; m7-sndprobe2).

    .venv/bin/python tools/pc/seq_build.py [--out build/pc/libsnd-fixtures/fixture.seq] [--notes N] [--gap TICKS] [--len TICKS]

A SEQ is the PS1 sequence format libsnd plays (SsSeqOpen / SsSeqPlay): a 15-byte header, then standard MIDI channel events, each
after a variable-length delta time, ending with the meta event FF 2F 00. The header, in big-endian order:

    0x00  4  "pQES" (as stored; the format's magic)
    0x04  4  version, 1
    0x08  2  resolution, ticks per quarter note
    0x0A  3  tempo, microseconds per quarter note (24 bits)
    0x0D  2  rhythm (time signature numerator, denominator as a power of 2)

Events: 8n/9n note off/on (two data bytes; a note-on of velocity 0 is a note off), Bn control change, Cn program change (one data
byte), running status (a data byte where a status byte would be repeats the last channel status), FF 51 03 tttttt tempo change,
FF 2F 00 end of track. libsnd's documented loop marks are control change 99 (NRPN MSB) with data 20 (loop start) and 30 (loop end);
the builder can write them but the fixtures do not use them.

This file only writes bytes from the public format description; no bytes from the disc or from the library are used, and the files
it writes are probe inputs, kept under build/ (never committed). `build_fixture_seq()` is the sequence the Redux fixtures play
(tools/pc/redux_libsnd_fixtures.py): N notes on channel 0 with program 0, each `length` ticks long, `gap` ticks apart. `parse()`
reads a SEQ back into its header and events (tests/test_seq_build.py round-trips it).

Exit status: 0 written, 2 setup error (an --out outside build/, a symlink, a directory or a file with another hard link, a write
error, a bad argument).
"""
import argparse
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

MAGIC = b"pQES"
VERSION = 1
HEADER_SIZE = 15
END_OF_TRACK = b"\xff\x2f\x00"
LOOP_CC = 99
LOOP_START = 20
LOOP_END = 30


def vlq(n):
    """The MIDI variable-length quantity of n (0 <= n < 2**28): 7 bits per byte, most significant first, bit 7 set on all but the last."""
    if not 0 <= n < 1 << 28:
        raise ValueError(f"delta time {n} out of range")
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(out))


def read_vlq(data, pos):
    """(value, next position) of the variable-length quantity at data[pos]; at most 4 bytes."""
    value = 0
    for i in range(4):
        if pos >= len(data):
            raise ValueError("delta time runs past the end")
        b = data[pos]
        pos += 1
        value = (value << 7) | (b & 0x7F)
        if not b & 0x80:
            return value, pos
    raise ValueError("delta time longer than 4 bytes")


@dataclass
class Event:
    """One event: `delta` ticks after the previous one. kind is note_on, note_off, program, control, bend (a = the 14-bit value,
    0x2000 the centre), tempo or end."""
    delta: int
    kind: str
    channel: int = 0
    a: int = 0          # note / program / controller / tempo (microseconds per quarter)
    b: int = 0          # velocity / value


@dataclass
class Seq:
    resolution: int = 480
    tempo: int = 500000          # microseconds per quarter note (120 bpm)
    rhythm: tuple = (4, 2)
    events: list = field(default_factory=list)


def header(seq):
    if not 1 <= seq.resolution <= 0xFFFF:
        raise ValueError("resolution out of range")
    if not 1 <= seq.tempo <= 0xFFFFFF:
        raise ValueError("tempo out of range")
    return MAGIC + struct.pack(">IH", VERSION, seq.resolution) + seq.tempo.to_bytes(3, "big") + bytes(seq.rhythm)


def build(seq, running_status=True):
    """The SEQ bytes of seq. The event list must end with an `end` event and hold no other."""
    if not seq.events or seq.events[-1].kind != "end" or any(e.kind == "end" for e in seq.events[:-1]):
        raise ValueError("the events must end with exactly one end event")
    out = bytearray(header(seq))
    last = None
    for e in seq.events:
        out += vlq(e.delta)
        if e.kind == "end":
            out += END_OF_TRACK
            continue
        if e.kind == "tempo":
            out += b"\xff\x51\x03" + e.a.to_bytes(3, "big")
            last = None
            continue
        if not 0 <= e.channel <= 15:
            raise ValueError("channel out of range")
        if e.kind == "bend" and not 0 <= e.a <= 0x3FFF:
            raise ValueError(f"bend value out of range in {e}")
        hi, data = {"note_off": (0x80, (e.a, e.b)), "note_on": (0x90, (e.a, e.b)), "control": (0xB0, (e.a, e.b)),
                    "program": (0xC0, (e.a,)), "bend": (0xE0, (e.a & 0x7F, e.a >> 7))}[e.kind]
        if any(not 0 <= d <= 0x7F for d in data):
            raise ValueError(f"data byte out of range in {e}")
        status = hi | e.channel
        if not (running_status and status == last):
            out.append(status)
        out += bytes(data)
        last = status
    return bytes(out)


def parse(data):
    """The Seq of SEQ bytes (note-on of velocity 0 stays note_on with b=0, as written)."""
    if len(data) < HEADER_SIZE + len(END_OF_TRACK) + 1:
        raise ValueError("too short for a SEQ")
    if data[:4] != MAGIC:
        raise ValueError("no pQES magic")
    version, resolution = struct.unpack_from(">IH", data, 4)
    if version != VERSION:
        raise ValueError(f"version {version}, not {VERSION}")
    seq = Seq(resolution=resolution, tempo=int.from_bytes(data[10:13], "big"), rhythm=(data[13], data[14]))
    pos, last = HEADER_SIZE, None
    while True:
        delta, pos = read_vlq(data, pos)
        if pos >= len(data):
            raise ValueError("event runs past the end")
        b = data[pos]
        if b == 0xFF:
            if data[pos + 1:pos + 3] == b"\x2f\x00":
                seq.events.append(Event(delta, "end"))
                pos += 3
                break
            if data[pos + 1:pos + 3] == b"\x51\x03":
                seq.events.append(Event(delta, "tempo", a=int.from_bytes(data[pos + 3:pos + 6], "big")))
                pos += 6
                last = None
                continue
            raise ValueError(f"unknown meta event at {pos:#x}")
        if b & 0x80:
            status = b
            pos += 1
        elif last is None:
            raise ValueError(f"running status with no status at {pos:#x}")
        else:
            status = last
        hi, ch = status & 0xF0, status & 0x0F
        kind = {0x80: "note_off", 0x90: "note_on", 0xB0: "control", 0xC0: "program", 0xE0: "bend"}.get(hi)
        if kind is None:
            raise ValueError(f"unsupported status {status:#x} at {pos:#x}")
        n = 1 if kind == "program" else 2
        d = data[pos:pos + n]
        if len(d) != n or any(x & 0x80 for x in d):
            raise ValueError(f"bad data bytes at {pos:#x}")
        pos += n
        if kind == "bend":
            seq.events.append(Event(delta, kind, ch, d[0] | d[1] << 7))
        else:
            seq.events.append(Event(delta, kind, ch, d[0], d[1] if n == 2 else 0))
        last = status
    if pos != len(data):
        raise ValueError(f"{len(data) - pos} bytes after the end of track")
    return seq


def build_fixture_seq(notes=2, length=240, gap=240, note=60, velocity=100, program=0, resolution=480, tempo=500000):
    """The fixtures' sequence: program `program` on channel 0, then `notes` notes of `length` ticks, `gap` ticks of rest after each,
    note-offs written as note-on velocity 0 (running status), and the end of track right after the last rest."""
    if notes < 1:
        raise ValueError("at least one note")
    ev = [Event(0, "program", 0, program)]
    delta = 0
    for _ in range(notes):
        ev.append(Event(delta, "note_on", 0, note, velocity))
        ev.append(Event(length, "note_on", 0, note, 0))
        delta = gap
    ev.append(Event(delta, "end"))
    return Seq(resolution=resolution, tempo=tempo, events=ev)


def build_notes_seq(notes, programs, resolution=480, tempo=500000, tail=0):
    """A sequence of absolute notes: `programs` {channel: program} first, then each (tick, channel, note, length, velocity) of
    `notes` keyed at `tick` and released (note-on velocity 0) `length` ticks later; the end of track `tail` ticks after the last
    event. Events at one tick keep the list's order, releases before key-ons (the allocator fixtures, rule A)."""
    if not notes:
        raise ValueError("at least one note")
    timed = []
    for i, (tick, ch, note, length, vel) in enumerate(notes):
        if tick < 0 or length < 1 or not 1 <= vel <= 0x7F:
            raise ValueError(f"bad note {notes[i]}")
        if ch not in programs:
            raise ValueError(f"channel {ch} has no program")
        timed.append((tick, 1, i, Event(0, "note_on", ch, note, vel)))
        timed.append((tick + length, 0, i, Event(0, "note_on", ch, note, 0)))
    timed.sort(key=lambda x: x[:3])
    ev = [Event(0, "program", ch, p) for ch, p in sorted(programs.items())]
    now = 0
    for tick, _, _, e in timed:
        e.delta, now = tick - now, tick
        ev.append(e)
    ev.append(Event(tail, "end"))
    return Seq(resolution=resolution, tempo=tempo, events=ev)


def build_timed_seq(events, programs, resolution=480, tempo=500000, tail=0):
    """A sequence of absolute events (D9 R2): `programs` {channel: program} first, then each (tick, kind, channel, a, b) of `events`
    (kind note_on (b = velocity, 0 a release), control or bend) in tick order, the list's order kept at one tick; the end of track
    `tail` ticks after the last."""
    if not events:
        raise ValueError("at least one event")
    timed = sorted(enumerate(events), key=lambda x: (x[1][0], x[0]))
    ev = [Event(0, "program", ch, p) for ch, p in sorted(programs.items())]
    now = 0
    for _, (tick, kind, ch, a, b) in timed:
        if tick < 0 or kind not in ("note_on", "control", "bend"):
            raise ValueError(f"bad event {(tick, kind, ch, a, b)}")
        if kind == "note_on" and ch not in programs:
            raise ValueError(f"channel {ch} has no program")
        ev.append(Event(tick - now, kind, ch, a, b))
        now = tick
    ev.append(Event(tail, "end"))
    return Seq(resolution=resolution, tempo=tempo, events=ev)


def data_offsets(data):
    """{"program": [offsets], "note": [offsets], "velocity": [offsets]} of the data bytes in SEQ bytes `data`: the program byte of
    each program change and the note / velocity byte of each note event. The Redux fixtures patch these bytes in RAM so the
    sequence plays a program and a note the opened VAB has (the VAB is the game's own; its bytes are never copied out)."""
    out = {"program": [], "note": [], "velocity": []}
    pos, last = HEADER_SIZE, None
    parse(data)  # validates
    while True:
        _, pos = read_vlq(data, pos)
        b = data[pos]
        if b == 0xFF:
            if data[pos + 1] == 0x2F:
                return out
            pos += 6
            last = None
            continue
        if b & 0x80:
            status = b
            pos += 1
        else:
            status = last
        hi = status & 0xF0
        if hi == 0xC0:
            out["program"].append(pos)
            pos += 1
        else:
            if hi in (0x80, 0x90):
                out["note"].append(pos)
                out["velocity"].append(pos + 1)
            pos += 2
        last = status


def ticks(seq):
    """The total length of seq in ticks (the sum of the deltas)."""
    return sum(e.delta for e in seq.events)


def main(argv=None):
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import buildpath  # noqa: E402
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", default="build/pc/libsnd-fixtures/fixture.seq")
    ap.add_argument("--notes", type=int, default=2)
    ap.add_argument("--len", dest="length", type=int, default=240)
    ap.add_argument("--gap", type=int, default=240)
    args = ap.parse_args(argv)
    try:
        data = build(build_fixture_seq(args.notes, args.length, args.gap))
        # The probe's output rules (redux_libsnd.checked_destination): under build/ by its own spelling, then an existing
        # destination must be a plain file with one hard link, and the bytes go through the no-follow writer that checks the open
        # descriptor again before it truncates (a second name would let the write reach a file outside build/).
        out = buildpath.under_build(Path(args.out), "--out", build=ROOT / "build", error=ValueError)
        buildpath.check_output_file(out, "--out", ValueError)
        try:
            out.parent.mkdir(parents=True, exist_ok=True)
        except OSError as e:
            raise ValueError(f"--out {out}: {e.strerror or e}") from e
        buildpath.write_output_file(out, data, "--out", ValueError)
    except ValueError as e:
        print(f"seq_build: {e}", file=sys.stderr)
        return 2
    print(f"seq_build: {out} {len(data)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())

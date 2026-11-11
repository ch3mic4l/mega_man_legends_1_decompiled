#!/usr/bin/env python3
"""The D9 R2 fixture batch: one probe-only fixture per S19 item (docs/sound-d9-plan.md, rows R2 and S19).

    .venv/bin/python tools/pc/redux_libsnd_fixtures.py --r2 [NAME,...] [--dwell 3600] --out build/pc/libsnd-r2

Each fixture plays its own synthetic SEQ (tools/pc/seq_build.py, build_timed_seq: the public format only, never bytes from the
disc) and calls the EXE's own libsnd/libspu while the New Game menu is held. Instead of a synthetic VAB body (which would need a
free bank slot and free SPU RAM the menu does not promise), the fixtures play the game's open menu VAB (ps 6, ts 48, the allocator
fixtures' bank) and set public-format header fields of it in RAM for the fixture's length: a tone's volume, pan, priority, bend
range or ADSR, a program's volume and pan, the bank's volume and pan. Every such poke is logged with its old value and written back
at the fixture's end (redux/libsnd_fixture.lua, "D9 R2"). Nothing of the VAB is copied out; the figures are register values.

t is in vblanks from the fixture's first call; a SEQ tick is 1/16 of a vblank (480 ticks per quarter at 120 bpm), so the SEQ
events below are written in vblanks too. Channels 0, 2 and 3 play program 1 and channel 1 program 2, as in the allocator
fixtures (redux_libsnd_fixtures.ALLOC_PROGRAMS).
"""
import seq_build

TICKS_PER_T = 16
PROGRAMS = {0: 1, 1: 2, 2: 1, 3: 1}
SPU_ENVX = 0x1F801C0C          # voice 0's ENVX; voice v at + 16 v

# public VAB header fields (offsets in their record)
TONE = {"pri": 0, "mode": 1, "vol": 2, "pan": 3, "center": 4, "fine": 5, "min": 6, "max": 7, "pbmin": 12, "pbmax": 13,
        "adsr1": 16, "adsr2": 18}
PROG = {"vol": 1, "pan": 4}
BANK = {"mvol": 0x18, "pan": 0x19}

# ADSR words (psx-spx "SPU ADSR"): FLAT is an instant attack to the maximum, held (sustain up, slowest), an instant release, so
# every sustained voice has the same level (rule A's ties); DECAY0 falls to 0 at once while the key is held; SLOWREL holds at the
# maximum and releases linearly in about 22 vblanks
FLAT = (0x000F, 0x1FC0)
DECAY0 = (0x0000, 0x4000)
SLOWREL = (0x000F, 0x1FCD)

# notes: in the menu VAB program 1 has one tone per key 60..75 and program 2 one per key 60..72 (the run's `vabtone` lines), so
# each note keys exactly one voice
NOTES_P1 = list(range(60, 76))
NOTES_P2 = list(range(60, 73))
NOTE = 60


def tone(prog, field, value):
    width = 2 if field in ("adsr1", "adsr2") else 1
    return {"area": "tone", "prog": prog, "off": TONE[field], "width": width, "value": value}


def prog_field(prog, field, value):
    return {"area": "prog", "prog": prog, "off": PROG[field], "width": 1, "value": value}


def bank(field, value):
    return {"area": "bank", "prog": 0, "off": BANK[field], "width": 1, "value": value}


def adsr(prog, words):
    return [tone(prog, "adsr1", words[0]), tone(prog, "adsr2", words[1])]


def neutral(prog=1, adsr_words=FLAT, **over):
    """Program `prog`'s gains and pans set to 127 / 64 at every level (tone, program, bank), its tones' ADSR to `adsr_words`;
    `over` replaces one: tone_vol, tone_pan, prog_vol, prog_pan, bank_mvol, bank_pan, plus any TONE field (pri, pbmin, ...)."""
    vals = {"tone_vol": 127, "tone_pan": 64, "prog_vol": 127, "prog_pan": 64, "bank_mvol": 127, "bank_pan": 64}
    vals.update({k: v for k, v in over.items() if k in vals})
    out = [tone(prog, "vol", vals["tone_vol"]), tone(prog, "pan", vals["tone_pan"]), prog_field(prog, "vol", vals["prog_vol"]),
           prog_field(prog, "pan", vals["prog_pan"]), bank("mvol", vals["bank_mvol"]), bank("pan", vals["bank_pan"])]
    out += [tone(prog, k, v) for k, v in over.items() if k in TONE]
    return out + adsr(prog, adsr_words)


def step(at, fn, *args):
    return {"at": at, "fn": fn, "args": list(args)}


def key_on_v(at, voice, prog=1, note=NOTE, vol=127):
    """SsUtKeyOnV(voice, vab, prog, tone 0, note, fine 0, vol, vol)."""
    return step(at, "SsUtKeyOnV", voice, "vab", prog, 0, note, 0, vol, vol)


def envx(at, voice):
    return step(at, "envx", SPU_ENVX + 16 * voice)


def seq_fixture(name, length, events, pokes=(), extra=(), open_at=0, poll=None):
    """A fixture that opens and plays its own SEQ at `open_at` and closes it at length - 2; `events` (tick in vblanks, kind, ch,
    a, b) as seq_build.build_timed_seq takes them, ticks scaled by TICKS_PER_T; `extra` more steps."""
    ev = [(t * TICKS_PER_T, k, ch, a, b) for t, k, ch, a, b in events]
    data = seq_build.build(seq_build.build_timed_seq(ev, PROGRAMS))
    steps = [step(open_at, "SsSeqOpen", "seq", "vab"), step(open_at, "SsSeqPlay", "acc", 1, 1)] + list(extra) + \
        [step(length - 2, "SsSeqClose", "acc")]
    steps.sort(key=lambda s: s["at"])
    return {"name": name, "len": length, "steps": steps, "poll": poll or {"eos": True}, "seq_hex": data.hex(),
            "pokes": list(pokes)}


def call_fixture(name, length, steps, pokes=(), poll=None):
    """A fixture of calls only (no SEQ of its own is played)."""
    return {"name": name, "len": length, "steps": sorted(steps, key=lambda s: s["at"]), "poll": poll or {}, "pokes": list(pokes)}


def notes(t, ch, keys, length, vel=100):
    """Key-on events of `keys` on channel ch at t and their releases `length` vblanks later."""
    out = []
    for k in keys:
        out.append((t, "note_on", ch, k, vel))
    for k in keys:
        out.append((t + length, "note_on", ch, k, 0))
    return out


def cc(t, ch, num, value):
    return (t, "control", ch, num, value)


def one_note_each(settings, ch=0, on=4, off=2, start=0, note=NOTE):
    """Sequential single notes on channel ch: for each (velocity, {controller: value}) the controllers first, then the note,
    `on` vblanks long, `off` vblanks apart. Returns (events, end t)."""
    ev, t = [], start
    for vel, ctl in settings:
        for num, value in ctl.items():
            ev.append(cc(t, ch, num, value))
        ev += notes(t, ch, [note], on, vel)
        t += on + off
    return ev, t


# --- the fixtures ------------------------------------------------------------------------------------------------------------
def fixtures():
    fx = []

    # S19 SpuGetKeyStatus status 3 and SpuSetKey(2, m): voice 0 (program 1) decays to 0 with its key held; voice 1 (program 2)
    # holds and releases slowly; masks of several voices; SpuSetKey with on_off 2, then 0, then 1
    ks = [key_on_v(0, 0, 1), step(0, "SpuGetKeyStatus", 0x1), envx(0, 0),
          key_on_v(2, 1, 2), step(2, "SpuGetKeyStatus", 0x2),
          step(20, "SsUtKeyOffV", 1), step(20, "SpuGetKeyStatus", 0x2), envx(20, 1),
          key_on_v(24, 2, 2),
          step(30, "SpuGetKeyStatus", 0x3), step(30, "SpuGetKeyStatus", 0x6), step(30, "SpuGetKeyStatus", 0x4),
          step(30, "SpuGetKeyStatus", 0x0), step(30, "SpuGetKeyStatus", 0x5),
          step(40, "SpuSetKey", 2, 0x4), step(40, "SpuGetKeyStatus", 0x4), step(42, "SpuGetKeyStatus", 0x4),
          step(50, "SpuSetKey", 0, 0x4), step(50, "SpuGetKeyStatus", 0x4), step(52, "SpuGetKeyStatus", 0x4),
          step(56, "SsUtKeyOffV", 0), step(56, "SpuGetKeyStatus", 0x1),
          step(60, "SpuSetKey", 1, 0x2), step(60, "SpuGetKeyStatus", 0x2), step(62, "SpuGetKeyStatus", 0x2),
          step(70, "SsUtKeyOffV", 1), step(70, "SsUtKeyOffV", 2)]
    fx.append(call_fixture("r2_ks", 90, ks, adsr(1, DECAY0) + adsr(2, SLOWREL), poll={"ks": True}))

    # S19 a key on/off pair in one tick, SsUtKeyOnV's queueing against SpuSetKey and the key status
    pair = [key_on_v(0, 4), step(0, "SsUtKeyOffV", 4),
            key_on_v(10, 5), step(20, "SsUtKeyOffV", 5), key_on_v(20, 5),
            key_on_v(30, 6), step(30, "SpuSetKey", 0, 0x40),
            key_on_v(40, 7), step(50, "SsUtKeyOffV", 7), step(50, "SpuSetKey", 1, 0x80),
            key_on_v(60, 8), step(60, "SpuGetKeyStatus", 0x100), step(62, "SpuGetKeyStatus", 0x100),
            key_on_v(70, 9), key_on_v(70, 9, note=64),
            step(80, "SsUtKeyOffV", 4), step(80, "SsUtKeyOffV", 5), step(80, "SsUtKeyOffV", 6), step(80, "SsUtKeyOffV", 7),
            step(80, "SsUtKeyOffV", 8), step(80, "SsUtKeyOffV", 9)]
    fx.append(call_fixture("r2_pair", 96, pair, adsr(1, FLAT), poll={"ks": True}))

    # S19 the SsUtKeyOnV hold: voice 0 keyed by SsUtKeyOnV, then 15 score notes in one tick; released at 34; then 1 and 2 notes
    hold_ev = notes(0, 0, NOTES_P1[:15], 20) + notes(40, 0, [NOTES_P1[0]], 10) + notes(60, 0, NOTES_P1[1:3], 10)
    fx.append(seq_fixture("r2_hold", 100, hold_ev, adsr(1, FLAT), open_at=4,
                          extra=[key_on_v(0, 0), step(38, "SsUtKeyOffV", 0)]))

    # S19 a 17-note overflow in one tick (program 1 has 16 keys: the 17th is program 2's), and the two extra notes one tick
    # after 15
    flat2 = adsr(1, FLAT) + adsr(2, FLAT)
    extra = notes(0, 2, NOTES_P1[15:16], 20) + notes(0, 1, NOTES_P2[:1], 20)
    fx.append(seq_fixture("r2_over", 50, notes(0, 0, NOTES_P1[:15], 20) + extra, flat2))
    later = notes(4, 2, NOTES_P1[15:16], 20) + notes(4, 1, NOTES_P2[:1], 20)
    fx.append(seq_fixture("r2_over2", 50, notes(0, 0, NOTES_P1[:15], 20) + later, flat2))

    # S19 tone priority (rule A with priorities): a: program 1 priority 10 on voices 0..7 (older), program 2 priority 0 on 8..14,
    # a new program-1 note; b: all 15 at priority 10, a new program-2 note at priority 0; c: as a with the priorities swapped
    # and a new program-1 note at priority 0
    def prio(name, p1, p2, newcomer, second, fill_p1=8):
        pk = adsr(1, FLAT) + adsr(2, FLAT) + [tone(1, "pri", p1), tone(2, "pri", p2)]
        ev = notes(0, 0, NOTES_P1[:fill_p1], 30)
        if fill_p1 < 15:
            ev += notes(1, 1, NOTES_P2[:15 - fill_p1], 30)
        ch, key = newcomer
        ev += notes(6, ch, [key], 10) + notes(16, ch, [second], 10)
        return seq_fixture(name, 50, ev, pk)
    fx.append(prio("r2_prio_a", 10, 0, (0, NOTES_P1[15]), NOTES_P1[8]))
    fx.append(prio("r2_prio_b", 10, 0, (1, NOTES_P2[0]), NOTES_P2[1], fill_p1=15))
    fx.append(prio("r2_prio_c", 0, 10, (0, NOTES_P1[15]), NOTES_P1[8]))

    # S19 the SsSetMono fold: CC10 0 / 127 / 32 notes in stereo, after SsSetMono, after SsSetStereo; a note held on channel 2
    # (CC10 0) across both calls
    def pans(t0):
        return one_note_each([(127, {10: 0}), (127, {10: 127}), (127, {10: 32})], start=t0)[0]
    mono_ev = pans(0) + pans(24) + [cc(0, 2, 10, 0)] + notes(48, 2, [NOTE + 2], 30) + pans(84)
    fx.append(seq_fixture("r2_mono", 110, mono_ev, neutral(), extra=[step(22, "SsSetMono"), step(60, "SsSetStereo"),
                                                                     step(70, "SsSetMono"), step(100, "SsSetStereo")]))

    # S19 the gain law and the default controllers: the first note with no controller sent, then velocity, CC7 and CC11
    gain_set = [(127, {}), (127, {7: 127, 10: 64, 11: 127}), (100, {}), (64, {}), (32, {}), (1, {}),
                (127, {7: 100}), (127, {7: 64}), (127, {7: 1}), (127, {7: 0}),
                (127, {7: 127, 11: 100}), (127, {11: 64}), (127, {11: 0}),
                (100, {7: 100, 11: 127}), (64, {7: 64, 11: 64}), (100, {7: 64, 11: 100})]
    ev, end = one_note_each(gain_set)
    fx.append(seq_fixture("r2_gain", end + 8, ev, neutral()))
    for name, over in (("r2_gain_t", {"tone_vol": 100}), ("r2_gain_p", {"prog_vol": 100}), ("r2_gain_b", {"bank_mvol": 100})):
        ev, end = one_note_each([(127, {}), (64, {7: 100})])
        fx.append(seq_fixture(name, end + 8, ev, neutral(**over)))

    # S19 the func_80070694 / func_80070634 gain: one held note, the sequence volume changed under it, then a new note
    sv = [(127, 127), (100, 100), (64, 64), (127, 0), (0, 127), (1, 1), (200, 200), (0xFFFFFFFF, 64), (127, 127)]
    svol_steps = [step(8 + 6 * i, "func_80070634", "acc", l, r) for i, (l, r) in enumerate(sv)]
    svol_steps += [step(64, "func_80070694", "acc", 0, 100, 50), step(70, "func_80070694", "acc", 0, 64, 64)]
    ev = notes(0, 0, [NOTE], 80) + notes(74, 2, [NOTE + 2], 6)
    svol_steps += [step(84, "func_80070634", "acc", 127, 127)]
    fx.append(seq_fixture("r2_svol", 96, ev, neutral(), extra=svol_steps))

    # S19 the pan law: CC10 across its range at centred tone/program/bank pans; then a held note's CC10 changed under it
    pan_vals = [0, 1, 16, 32, 48, 63, 64, 65, 80, 96, 112, 126, 127]
    ev, end = one_note_each([(127, {10: p}) for p in pan_vals])
    ev += notes(end, 2, [NOTE + 2], 14) + [cc(end, 2, 10, 64), cc(end + 4, 2, 10, 0), cc(end + 8, 2, 10, 127)]
    fx.append(seq_fixture("r2_pan", end + 22, ev, neutral()))
    for name, over in (("r2_pan_t", {"tone_pan": 32}), ("r2_pan_p", {"prog_pan": 96}), ("r2_pan_b", {"bank_pan": 32})):
        ev, end = one_note_each([(127, {10: p}) for p in (0, 32, 64, 96, 127)])
        fx.append(seq_fixture(name, end + 8, ev, neutral(**over)))

    # S19 the bend endpoints: one held note under a sweep of 14-bit bend values (pbmin 12, pbmax 2, so the two ranges read
    # apart); then a note keyed while the channel is bent; r2_bend_s swaps the two bytes
    bends = [0x0000, 0x0001, 0x0080, 0x1000, 0x1FFF, 0x2000, 0x2001, 0x2080, 0x3000, 0x3F80, 0x3FFF, 0x2000]
    ev = notes(0, 0, [NOTE], 4 + 4 * len(bends)) + [(4 + 4 * i, "bend", 0, b, 0) for i, b in enumerate(bends)]
    t = 8 + 4 * len(bends)
    ev += [(t, "bend", 2, 0x3FFF, 0)] + notes(t, 2, [NOTE], 6) + [(t + 8, "bend", 2, 0x2000, 0)]
    fx.append(seq_fixture("r2_bend", t + 14, ev, neutral(pbmin=12, pbmax=2)))
    ev = notes(0, 0, [NOTE], 16) + [(4, "bend", 0, 0x0000, 0), (8, "bend", 0, 0x3FFF, 0), (12, "bend", 0, 0x2000, 0)]
    fx.append(seq_fixture("r2_bend_s", 24, ev, neutral(pbmin=2, pbmax=12)))

    # S19 the volume scales of SsSetMVol, SsSetSerialVol (inputs 0 and 1), SsSetRVol, and SsUtSetReverbDepth (R1: it writes
    # vLOUT/vROUT too; the reverb core is S20's); last, so the other fixtures run at the game's own volumes
    vals = [(0, 0), (1, 1), (2, 2), (0x3F, 0x40), (0x41, 0x7E), (0x7F, 0x7F), (0x80, 0xFF), (0x7FFF, 0xFFFFFFFF)]
    vol = [step(2 * i, "SsSetMVol", l, r) for i, (l, r) in enumerate(vals)]
    vol += [step(20 + 2 * i, "SsSetSerialVol", 0, l, r) for i, (l, r) in enumerate(vals)]
    vol += [step(38, "SsSetSerialVol", 1, 0x40, 0x7F)]
    vol += [step(42 + 2 * i, "SsSetRVol", l, r) for i, (l, r) in enumerate(vals)]
    vol += [step(60 + 2 * i, "SsUtSetReverbDepth", l, r) for i, (l, r) in enumerate(vals)]
    vol += [step(80, "SsSetMVol", 0x7F, 0x7F), step(80, "SsSetSerialVol", 0, 0x7F, 0x7F), step(80, "SsSetSerialVol", 1, 0, 0),
            step(80, "SsSetRVol", 0, 0), step(80, "SsUtSetReverbDepth", 0, 0)]
    fx.append(call_fixture("r2_vol", 86, vol))
    return fx


FUNCTIONS = ("SsSetMVol", "SsSetSerialVol", "SsSetRVol", "SsUtSetReverbDepth", "SpuSetKey", "SsSetMono", "SsSetStereo",
             "func_80070634", "func_80070694", "SsUtKeyOnV", "SsUtKeyOffV")


def select(only=None):
    """The R2 fixtures, or those named in `only` (a list), in the batch's order; ValueError names an unknown one."""
    fx = fixtures()
    if not only:
        return fx
    known = {f["name"] for f in fx}
    bad = [n for n in only if n not in known]
    if bad:
        raise ValueError("unknown R2 fixture(s): " + ", ".join(bad))
    return [f for f in fx if f["name"] in only]

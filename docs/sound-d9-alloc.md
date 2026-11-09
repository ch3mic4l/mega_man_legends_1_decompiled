# D9: the libsnd voice allocator and pitch rules (S11, S13)

The jingle capture (`docs/pc-port.md`, "Game-over jingle (D9 S13)") left five rules open: A (voice stealing), B (the cascade A
starts), P and R (pitch), K (key off at the end). Task `m7-sndalloc2-r1` measured each one with synthetic sequences in PCSX-Redux
(`tools/pc/redux_libsnd_fixtures.py --alloc / --adsr / --tone`) and changed the native libsnd (`src/pc/psyq/libsnd_seq.c`) to
match; `m7-sndalloc2-r2` corrected the same-tick case of rule A. All five are resolved. Two sub-rules stay open [?]: whether a
higher tone priority protects a held voice (every fixture tone has priority 0), and a second overflow in one tick (17 notes).

Tags as in `docs/pc-port.md`: [M] measured in Redux, [P] psx-spx, [A] a choice with no evidence, [?] untested. The fixtures play
the game's own menu VAB (`ps` 6, `ts` 48) in RAM, with the program, note and ADSR/tone bytes patched there. No VAB bytes or library
table values are copied into the repo; the rules below are formulas fitted to the fixtures' key-on pitches and masks.

## The fixture tool

`--alloc "TICK@CH:NOTE+LEN,..."` builds a sequence of absolute notes (`tools/pc/seq_build.py`, `build_notes_seq`). At one tick,
releases come before key ons, and the channels' programs come first: channels 0, 2 and 3 play program 1, channel 1 program 2. The
probe runs it with `SsSeqOpen` / `SsSeqPlay` / `SsSeqClose` and records each `SpuSetKey` mask with its tick. `--adsr
PROG:ADSR1:ADSR2` gives a program's tones another envelope. `--tone PROG:CENTER:FINE` sets each tone's centre note and fine tune
(rules P and R). Results go to `build/pc/<out>/figures.txt` ("keys:" lines: on/off, mask, tick). The probe's own sound effect on
voice 17 (mask 0x020000) shows in every run and is not part of the allocator.

## Rule A: stealing a voice [M]

With no free voice in 0..limit-1 (limit = `SsSetReservedVoice`, 15 in the game), libsnd takes the voice with the **lowest current
envelope level (ENVX)**. A tie goes to the **older key on**, then to the **lower index**. A releasing voice is not free until its
level reaches 0, and at 0x7FFF it loses to a voice still in its attack. **Voices keyed in the same tick are the last resort**: they
are taken only when no other voice is a candidate, in the same order. In A4a that is level tie, age tie, lowest index, so voice 0.
The note it replaces is gone: the new note's release keys the voice off, and the old note's release finds no voice. With no
candidate at all (no reservation, the voice held by `SsUtKeyOnV`), the note is dropped. Native code now searches for a free voice,
then makes one stealing pass over the other voices and, if that finds nothing, one over the same-tick voices (`pick()`). Before
`m7-sndalloc2`, it tried releasing voices by level first and held voices only after them, by priority and age with no regard to
level, with same-tick voices among them.

A hypothesis, not established: A4a's polled ENVX is 0 on every voice at t=2, so the last-resort order may simply be the plain rule
reading levels before the tick's key on lands. The replay needs the order: with same-tick voices competing in the normal pass,
native falls to 13 of 15 jingle groups and 35 of 38 key ons. **[?]** A second overflow in one tick (17 notes) is unmeasured; native
takes voice 0 again by the same order.

| fixture | pattern (ticks) | Redux key masks (tick) | what it shows |
|---|---|---|---|
| A1 | `--adsr` program 1 slow attack; ch 1 (program 2): 10 notes at 0; ch 0: 5 at 2; ch 2: 1 each at 4, 6, 8 | on 3FF @2, on 7C00 @3, on 400 @5, on 400 @7, on 400 @9, off 400 @39, off 3FF @61, off 7FFF @63 (end), off 7FFF @83 (close) | each ch-2 note steals voice 10, in its attack: the lowest polled ENVX (0x0B74 against 0x7FFF on voices 0..9, then 0x0B88 and 0x0B6C after each re-key), the tie with voices 11..12 going to the lower index. Raw log only (`alloc-A1/run1/fixture.log`): no `figures.txt` |
| A2 | ch 0: 15 notes at 0 (5 of length 2, 10 of length 60); ch 1: 5 at 6; ch 2: 1 at 14 | on 7FFF @2, off 1F @3, on 1F @7, on 20 @15, off 20 @35, off 1F @57, off 7FFF @61 (end), off 7FFF @81 (close) | the tick-6 notes take the 5 released voices; the tick-14 note steals voice 5 (the oldest sustained voices tie; the lower index wins) |
| A3 | `--adsr` program 1 slow attack, program 2 fast; ch 1: 13 notes at 0 (voices 0..12, voice 0 released at 4); ch 0: 2 at 6; ch 2: 1 at 8 | on 1FFF @2, off 1 @5, on 6000 @7, on 2000 @9, off 2000 @29, off 4000 @67, off 7FFF @81, off 7FFF @101 | the tick-6 notes take the free voices 13 and 14; the tick-8 note steals voice 13 (in its slow attack: the lowest ENVX, lower index than 14) over the releasing voice 0 and the sustained voices 1..12 |
| A4a | ch 0: 15 notes at 0, length 40; ch 2: a 16th at 0, length 20 | on 7FFF @2, off 1 @21, off 7FFF @41, off 7FFF @61 | the 16th note takes voice 0, keyed in that same tick (voice writes in the run's log: addr 0x12650, vl 0x4F4, the extra note's, as A4b's steal at t=3); off 1 @21 is that note's release (start 0 + length 20 + 1, the shape of A4b's off 1 @22) |
| A4b | as A4a, the extra note at 1 on ch 2 | on 7FFF @2, on 1 @3, off 1 @22, off 7FFF @41, off 7FFF @61 | voice 0 is stolen (same level, same age, lowest index); priority 0 on both, so no protection is seen |
| A5 | ch 1: 16 notes at 0 | on 1FFF @2, off 1FFF @61, off 1FFF @81 | 13 voices keyed: program 2 has no tone for the top three notes |
| nm0, nm1 | `0@0:60+40,0@0:62+40,1@1:64+30,1@1:65+30` | on 3 @2, on C @3, off C @32, off F @41, off F @61 | the lowest free voices in order; the two runs agree |

The end and close masks equal the voices each score keyed (0xF, 0x1FFF, 0x7FFF), at the end and again at the close: the rule K
evidence below. `src/pc/sndtest/seqtest.c` checks rule A with rendered envelopes (ADSR 280Fh/1FCCh, three voices: a note in an
attack is stolen before an older sustained voice, a voice keyed in the same tick is passed over while another candidate exists,
ties go to the lower index), the A4a overflow (limit 15, 16 notes: voice 0 has the 16th note's parameters and is keyed off at that
note's release) and that a note with no candidate is dropped (no reservation, a voice `SsUtKeyOnV` holds).

**[?] Tone priority.** The code still orders by the VAB tone's priority byte first (a held voice whose priority is above the new
note's is not taken). Every fixture tone has priority 0, so no measurement supports or contradicts this.

## Rule B: the cascade [M]

The jingle's B groups took other voices only because an earlier group had stolen the wrong voice (rule A). With rule A fixed, the
replay of the recorded calls puts every B group on Redux's voices (results below). No separate rule is needed.

## Rules P and R: the pitch [M, with the call's fine [A]]

For a note on a tone with centre `centre` and fine tune `tone_fine`, with the call's fine tune `fine` (both 1/128 semitone; a
sequence's note has `fine` 0):

    sf    = (fine + tone_fine) >> 3          the fine tune in 1/16 semitone
    carry = sf >> 4;  sf &= 15               a full semitone of fine tune moves the note up
    calc  = note - centre + 60 + carry
    i     = 16 * (calc mod 12) + sf          the 1/16-semitone step inside the octave
    step  = floor(4096 * 2^(i / 192)) shifted by (calc / 12 - 5), a right shift truncating

0x1000 is the centre note. **P** [M]: the tone's fine tune raises the pitch, kept to 1/16 semitone (the old code subtracted it: the
sign was the bug). **R** [M]: the step is **floored**, not rounded. Evidence: nine `--tone` runs over three samples, 29
notes each, 261 key ons in all. The formula with floor gets all 261 pitches right. With rounding, runs 2-9 would miss 16, 7, 6, 1,
15, 4, 4 and 7 notes. The `--tone` pairs used were centre:fine 52:7 62:15, 72:39 82:47, 92:71 102:79, 112:103 120:111,
56:119 66:127, 76:3 86:85, 96:61 106:93 and 116:29 64:51 (chosen for the fixtures). `seqtest.c` keeps the measured vectors 0x101D
(tone fine 16 raises the pitch), 0x16A0 (floor; rounding gives 0x16A1) and 0x8B1 (centre 66, fine 57, note 55: the jingle capture's
0x6A180 key on).

**[A]** All nine runs play a sequence and the probe caps a tone's fine at 127, so no fixture calls `SsUtKeyOnV` or reaches a sum of
128. The call's fine adding to the tone's, and `carry`, are therefore choices; `seqtest.c` pins them as such (call fine 16: 0x101D;
tone 120 + call 8: the next semitone). A `calc` below 0 floor-divides; no fixture reaches it. The octave shift is clamped to
-31..+16 for the API's s16 note and fine (no game caller): the extreme notes give the top pitch and 0.

## Rule K: key off at the end [M]

The end key off does not come from SsInit. In the tick after a game stop (`_SsSndPlay_8007013c`, `func_80070114`), an
`SsSeqClose` / `SsSepClose` or the end of the score, Redux keys off **every voice the score has keyed since SsSeqOpen**, sounding
or not. The mask is kept after the key off (the close after the end writes it again) and is OR'd with the track's active voices;
native `Track.keyed` holds it, and `release_all()` writes it. The jingle's 0x7FFF at -84, +1 and +440 follows because the menu
music had keyed all 15 voices. Voices held by `SsUtKeyOnV` that the score never keyed are not keyed off. In a tick the key off goes
out at once (`pc_spu_key_off`); outside one it is queued (`pc_snd_spu_key_off`). [A]: a rewind keeps the mask; the loop rewind,
pause and mode-1 restart still use `silence()`. [A]: every fixture plays one score, so overlapping scores are unmeasured: the mask
also keys off a voice another score or `SsUtKeyOnV` has taken since, while that voice's note stays active for its new owner. Checks: `seqtest.c` (the close keys off voice 0; the end leaves voice 1, held by
`SsUtKeyOnV`, sounding; a third score keys voices 0 and 1 and keys off 0x3 at its end and again at its close) and `pc_sndtest` (the
sequence that ends in tick 4 keys off only its voice 0: "tick 4 1 0").

## Rule T: the stamp [M]

Live ticks are stamped one tick before Redux's (Redux 440, live 439). This is a stamp offset, not a timing error.

## Results (the jingle, before → after)

**Replay** (the recorded calls replayed natively, `build/pc/libsnd-r2`, re-run with the same-tick rule of r2; its trace is
byte-identical to r1's, since no tick of this capture runs out of other candidates): 9 of 15 key-on groups on Redux's voices →
**15 of 15**; key ons on the recorded voice 25 of 38 → **38 of 38**. The whole bank replay pairs 1,273 key ons (537 on the same
voice); SE 384/384; EOS at 13,286 / 13,808. `make pc-libsnd` PASS (2,963 equal, 85 acknowledged); `pc_sndtest` PASS (2,168 checks).

The bank figure fell from 551 to 537 with the rules of r1, while the ticks with other masks improved (2,112 to 2,090). That the
fall is a cascade from other scores' voice choices is a hypothesis; no run isolates it.

**Live** (`tools/pc/libsnd_live.py`, window -420..+520; measured with rules A, P, R and the first form of K, not re-run for r2's
same-tick rule):

| measure | Redux | live before | live after |
|---|---|---|---|
| key ons on Redux's voice (of 38) | 38 | 26 | 37 |
| key-on groups on other voices (of 15) | 0 | 6 (A ×2, B ×4) | 1 (group 9, A) |
| ticks with a key mask | 19 | — | 18 |
| key-off ticks | 15 | 14 | 14 |
| first key off | +1 0x7FFF | +15 0x4 | +1 0x7FFF |

The one live group left (9) is a voice choice inside a tie of release state that the live run reaches at another render phase
than Redux. The key-off masks left (around +21/+27, the missing 0x80 at +164, +181/+183) follow from that state and from the
earlier voice choices, not from a missing rule.

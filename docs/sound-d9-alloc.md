# D9: the libsnd voice allocator and pitch rules (S11, S13, S21)

The jingle capture (`docs/pc-port/libsnd-libspu-stubs.md`, "Game-over jingle (D9 S13)") left five rules open: A (voice stealing), B (the cascade A
starts), P and R (pitch), K (key off at the end). Task `m7-sndalloc2-r1` measured each one with synthetic sequences in PCSX-Redux
(`tools/pc/redux_libsnd_fixtures.py --alloc / --adsr / --tone`) and changed the native libsnd (`src/pc/psyq/libsnd_seq.c`) to
match; `m7-sndalloc2-r2` corrected the same-tick case of rule A. All five are resolved. Three points stay open [?]: whether a
higher tone priority protects a held voice (every fixture tone has priority 0), a second overflow in one tick (17 notes), and what
a voice is worth to rule A after its sample ended on a mute block (jingle group 9, "Results"). D9 S18 (`m7-sndphase1-r1`, recording R1)
settled the last two from Redux: the tick's key write (rule T) and the cause of group 9, a Redux ENVX deviation. D9 S19
(`m7-sndfix2-r1`, recording R2) settled the first two: tone priority and the 17-note overflow (below), and dropped the `SsUtKeyOnV`
hold.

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
envelope level (ENVX)**. A tie goes to the **older key on**, counted in key ons, not ticks (S19, R2 `r2_over`: in one tick on
15 voices the 16th note takes voice 0 and the 17th voice 1, whose key on is now the oldest; native keeps a key-on serial). A releasing voice is not free until its
level reaches 0, and at 0x7FFF it loses to a voice still in its attack. **Voices keyed in the same tick are the last resort**: they
are taken only when no other voice is a candidate, in the same order. In A4a that is level tie, age tie, lowest index, so voice 0.
The note it replaces is gone: the new note's release keys the voice off, and the old note's release finds no voice. With no
candidate at all (no reservation, or every voice of higher priority), the note is dropped. A voice `SsUtKeyOnV` keyed is no
exception (S19, R2 `r2_hold`): rule 1 passes over it while a free voice is left, and rule 2 may take it like any voice keyed earlier:
the 15th note of a tick took it, after voices 1..14. Before S19 native held it against the scores until `SsUtKeyOffV`. Native code now searches for a free voice,
then makes one stealing pass over the other voices and, if that finds nothing, one over the same-tick voices (`pick()`). Before
`m7-sndalloc2`, it tried releasing voices by level first and held voices only after them, by priority and age with no regard to
level, with same-tick voices among them.

A hypothesis, not established: A4a's polled ENVX is 0 on every voice at t=2, so the last-resort order may simply be the plain rule
reading levels before the tick's key on lands. The replay needs the order: with same-tick voices competing in the normal pass,
native falls from 14 to 13 of 15 jingle groups and from 37 to 35 of 38 key ons (re-measured on the corrected banks). A second
overflow in one tick (17 notes) takes voice 1 [M] (S19, R2 `r2_over`, and `r2_over2` with the two extra notes one tick later).
**[?]** Likewise a layered note with no
other candidate: its later tone can take the voice its own earlier tone took in that tick (no fixture has a layered overflow).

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
note's release) and that a note with no candidate is dropped (no reservation). Since S19 its `r2_fixtures()` replays each R2
allocation fixture (`r2_hold`, `r2_over`, `r2_over2`, `r2_prio_a/b/c`).

**Tone priority [M]** (S19, R2 `r2_prio_a/b/c`: 15 voices, program 1 on 0..7 and program 2 on 8..14 at tone priorities 10 and 0). The
VAB tone's priority byte orders first: a priority-10 note takes voice 8, the oldest priority-0 voice, over older priority-10 voices
(then voice 9 for a second note); a priority-0 note facing 15 priority-10 voices is dropped, with no key on and no key off; with the
priorities swapped a priority-0 note takes voice 0 (then voice 1). An equal priority may be taken, a higher one is protected.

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
music had keyed all 15 voices. Voices held by `SsUtKeyOnV` that the score never keyed are not keyed off. In a tick the key off joins
the tick's note keys, written at the next tick's start (rule T); outside one it is queued (`pc_snd_spu_key_off`). [A]: a rewind keeps the mask; the loop rewind,
pause and mode-1 restart still use `silence()`. [A]: every fixture plays one score, so overlapping scores are unmeasured: the mask
also keys off a voice another score or `SsUtKeyOnV` has taken since, while that voice's note stays active for its new owner. Checks: `seqtest.c` (the close keys off voice 0; the end leaves voice 1, held by
`SsUtKeyOnV`, sounding; a third score keys voices 0 and 1 and keys off 0x3 at its end and again at its close) and `pc_sndtest` (the
sequence that ends in tick 4 keys off only its voice 0, written at tick 5 by rule T: "tick 5 1 0").

## Rule T: the tick's key write [M]

**The recording wins over the old note** ("Live ticks are stamped one tick before Redux's ... a stamp offset, not a timing error"):
the offset is real, and it is a rule. Recording R1 (`tools/pc/redux_libsnd.py`, its `tick` lines; `docs/sound-d9-reverb.md`,
"Redux recordings R1 and R3") logs every entry of the library's sequencer tick `SsSeqCalledTbyT`. Its first call is the key write
`func_800725E0`: per voice `SpuGetVoiceEnvelope` (the only ENVX loads of the run: 6,915 in frames 14,880..15,340, all at its pc), then
`SpuSetKey(0, offs)`, `SpuSetKey(1, ons)` and `SpuSetReverbVoice` (EON), and only then does it walk the scores. So the key ons and offs
a tick's events ask for, and the EON bits of the voices they key, reach the SPU at the **start of the next tick**. Figures: one tick per
frame (15,350 ticks, frames 1,522..16,871); the game-over `SsSepPlay` at 14,889 comes after that frame's tick; the jingle's first note
(MIDI tick 12 = 8.57 nominal hooks) is dispatched in the 9th tick after the play and keyed on in the 10th, frame +10 (before S18 native
keyed it at +9, the "stamp offset"). Rule A's levels are therefore read before the tick's own key ons land, which is the hypothesis
under rule A above (A4a's polled ENVX 0 at t=2).

Native since S18 (`src/pc/psyq/libsnd_seq.c`, `seq_key_flush`): the sequencer's note ons and offs, the end mask of rule K and their
EON bits collect in two masks; the next tick writes them after the queued `SsUtKeyOffV`/`SsUtKeyOnV` keys. A key on cancels a queued
off of the same voice and an off a queued on [M] (S19, R2 `r2_pair`; `SpuSetKey` writes at once and leaves this queue alone); a game stop or `SsUtKeyOnV`/`SsUtKeyOffV` of a voice cancels its queued score keys
[A]. `pc_snd_seq_flush()` writes the last tick's keys for a caller that stops ticking (the census).

**Left [?]:** the stage score's first note (mask 0x3, MIDI tick 50 at 48 per quarter, 400,000 µs = exactly 25.000 nominal hooks) is
keyed one tick early natively (14,839 against Redux's 14,840 in the scripted capture; 9,005/9,006 in the game-over replay). Its second
note (97.000 hooks) is on Redux's tick, so it is not a plain tie rule; it may be the tick clock's phase at the play (Redux's ticks are
vblanks, native's nominal 60 Hz hooks).

## Results (the jingle, before → after)

**A correction (`m7-sndgover2`).** Until now the bank replay's sample bytes were wrong: `libsnd_check.py` took the first `fsize`
bytes of the stored VAB, which keeps the zero pad between the head and the body (the body starts on the next 0x800 boundary;
`docs/sound-d9-study.md`, "Container detail") and cuts as many bytes off the end. Every sample but a bank's first started 0x7E0 or
0x1E0 bytes late. The live game was never affected: in its SPU RAM all 46 samples of the three banks checked (ids 0, 3, 4) start on a
zero block after a block with the end flag; in the old replay's RAM, 3 of 46 did. The replay's earlier 15 of 15 relied on those bytes (a
sample that ends on the real bytes looped on the wrong ones). The rules were fitted to the Redux fixtures and are not affected.

**Replay** (the recorded calls replayed natively, `tools/pc/libsnd_check.py --json build/pc/libsnd-gover.json --acknowledged config/pc_libsnd_gover_acknowledged.yaml --bank-diagnostic --require-evidence`, corrected banks):
**14 of 15** key-on groups on Redux's voices and **37 of 38** key ons on the recorded voice (before the rules of `m7-sndalloc2`: 9 and 25,
on the wrong bytes). Group 9 is the only one that differs, as in the live run. The whole bank replay pairs 1,273 key ons, **824 on the same
voice** (537 on the wrong bytes); ticks with other masks 2,079 (2,090); SE 384/384; EOS at 13,286 / 13,808. The scripted capture: 58 of its
81 score key ons on the recorded voice (46 on the wrong bytes), SE 88/88. `make pc-libsnd` PASS (2,963 equal, 85 acknowledged, 163
bank differences acknowledged: the scripted capture's digest was retaken, its count is unchanged).

**After rule T (S18):** the game-over replay keeps 14 of 15 groups and 37 of 38 jingle key ons (group 9, below) and pairs its 1,273 key
ons **1,250 on the same voice** (824), native minus recorded tick +0 ×1,271 and −1 ×2 (the stage score's first note, rule T); ticks
with other masks 626 (2,079), of 1,498 ticks with a key mask; SE 384/384; EOS unchanged. The scripted capture: **81 of 81** score key ons on the recorded voice, +0 ×79 and −1 ×2 (the same
first note); its ticks with other masks fall from 161 to 38, acknowledged in `config/pc_libsnd_acknowledged.yaml` (boot key offs at
ticks 1 and 4, the first note, and 34 key-off ticks from 15,140 where Redux's mask also carries voices 11..13 of a chord keyed again and
again, which native keys off once [?]). `make pc-libsnd` PASS (2,963 equal, 85 acknowledged, 40 bank differences acknowledged). The
live table below was not re-run for S18.

**Live** (`pc_game --trace-sound --trace-state`, `tools/pc/libsnd_live.py LOG build/pc/libsnd-gover.json --require-evidence`, window -420..+520; re-run on the tree with r2's same-tick rule: the
figures of the table did not change):

| measure | Redux | live before | live after |
|---|---|---|---|
| key ons on Redux's voice (of 38) | 38 | 26 | 37 |
| key-on groups on other voices (of 15) | 0 | 6 (A ×2, B ×4) | 1 (group 9, A) |
| ticks with a key mask | 19 | — | 18 |
| key-off ticks | 15 | 14 | 14 |
| first key off | +1 0x7FFF | +15 0x4 | +1 0x7FFF |

The key-off masks left (around +21/+27, the missing 0x80 at +164, +181/+183) follow from group 9's voice choice, not from a missing rule: the
live run's voice 7 is taken at +130, so the score's key off of it at +164 (Redux: `off 0x80`) has no voice left.

### Group 9: a Redux ENVX deviation [M]

Redux keys voices 11, 12, 14 at +131; native (live and corrected replay alike) 7, 11, 14. Voice 14 is free, on both sides. Two more tones need a steal.
(Since S18 the replay's group 9 is native 7, 11, 14 with mask 0x4880 against Redux's 0x5800 at its key-write tick: the same choice.)

| at the steal (live +130, native state, debug print not in the tree) | voice 7 | voices 11, 12, 13 | others |
|---|---|---|---|
| keyed | +26, sample 0x6A180, ADSR 80FF/5FCD, held to +164 | +129, in attack | sustained or releasing |
| envelope | phase off, level 0 | attack, level 0x0B7C | 0x7D27 .. 0x7FFF |

The sample at 0x6A180 has a Loop Start at its second block and ends after 910 blocks on flag code 1 (Loop End, Loop Repeat clear), which
psx-spx calls "Force Release and set ADSR Level to Zero" [P]. At pitch 0x8B1 that is 63.8 vblanks, so voice 7's envelope ends near +90 and
rule A takes it at level 0. Redux passes over voice 7 and takes 11 and 12, in their attack. The old capture had no ENVX or ENDX reads of
voice 7 (`voices` and `keys` around +130, +131: `on 0x3800`, `on 0x5800`, and `off 0x80` at +164).

**R1 measured why** (`--reads 14880-15340`, `--snaps`; frames of that run, the play at 14,889, so +130 = 15,019):

- **Voice 7, the library's view:** every ENVX load (`SpuGetVoiceEnvelope` in the key write) reads **0x7FFF from 14,917 to 15,053**, so
  the library sees a sustained voice at the steal; after the score's key off (15,053) it reads the release, 0x7A47 at 15,054 to 0 at
  15,076; the voice is keyed again at 15,123.
- **Voice 7, Redux's mixer** (save-state snapshots): at 14,950 on, sustain, level 0x7FFF, current 0x6BF00 (loop 0x6A190); from 15,010 on
  `on` 0, level 0, envelope state 2 and ENDX bit 7 set (ENDX 0xFFF89B at 15,010, 0xFFC4DB at 15,020). The mixer ended the voice on the
  code-1 block, near native's +90 (14,979), as psx-spx says.
- **Why they differ:** Redux answers an ENVX read with `reconstructEnvelope(ch, readerCycle())` (`src/spu/registers.cc`, `readRegister`,
  case 12), rebuilt from the key-on cycle and the ADSR settings; the ADPCM end that stops the mixer never reaches it. So Redux reports a
  level its own mixer no longer has, and its library steals 11 and 12 (in their attack, about 0xB3C) rather than voice 7.
- **Voice 5** (keyed at 14,905 and 14,969, keyed off at 14,910 and 15,019): its ENVX loads match the mixer on both notes (attack to
  0x7FFF, release from 0x7D27 at 15,020 to 0 by about 15,035; 0x7CCF in the 15,020 snapshot). The library makes **no ENDX read** in the
  whole window, so ENDX plays no part in rule A.

This is a Redux-against-psx-spx contradiction in Redux's ENVX register, not a library rule: native keeps psx-spx (code 1 ends the
envelope at 0) and with it its voice 7, as an acknowledged deviation (the psx-spx-first rule the GPU, GTE and CD layers follow,
`docs/pc-port.md`: Redux only where psx-spx is silent; for the SPU it is applied here without a ruling of its own, a question for the user). Following Redux instead would mean an ENVX that ignores sample ends, i.e. E3 below; that choice is the user's. The earlier
experiments, for the record:

| experiment (replay) | jingle groups | jingle key ons | bank key ons on the same voice |
|---|---|---|---|
| none (committed) | 14 | 37 | 824 |
| E1: an ended voice whose note is held is never stolen | 11 | 34 | 815 |
| E3: code 1 does not mute (the voice loops on) | 15 | 38 | 821 |

E1 is refuted. E3 fixes the group and costs 3 bank key ons, and it contradicts psx-spx, so it is not applied. R1 shows Redux does not keep looping
(its mixer stops the voice); only its ENVX register keeps the level.

## Bank-transfer pacing (L)

The two `SsVabTransBodyPartly` runs before the jingle (bank 3, 60 calls; bank 4, 80), against the capture: both sides span the same frames, -64..-40 and -38..-6, in
batches of 5 calls every 2 frames. Calls per frame (Redux/live) differ only at the ends of each run: -64 2/1, -40 3/4, -38 3/2, -6 2/3; the other 26 frames are equal. So live is
one call behind Redux through each run: Redux's cumulative lead is +1 from -64 through -42 and from -38 through -8, and 0 at -40 and -6. That is one phase difference per run, and its two ends are the four
per-frame count differences; they are not four separate moves. Sector identities are not paired here, so this says nothing about how many sectors arrive at another frame. Probably the loader's CD phase [?], not traced; the calls are the game's, so no libsnd rule is involved.

It cannot change the heard result, so it is not implemented. Each sector is complete and in place before any voice can read it: the live WAV is digital silence from -70 through
+8 (all 114,660 sample values are 0, the transfers lie inside), the first non-zero value is at about +8.8 with the first key on at +9, and the last transfer call is 15 frames
before that key on (Redux: 16, -6 to +10). No voice sounds during the transfers, so the order in which the sectors land is inaudible. Redux's own output is not captured; its key offs (-84 to -82, `0xFF0000`, `0x7FFF`) and its
next key on (+10) bound the same window.

## R5 and S21: the stage score over a long run

Task `m7-sndbgm1` (2026-11-10). **R5** is the long stage-music recording: `tools/pc/redux_libsnd.py --press-file config/pc_r5_bgm.press
--until-pass 21000 --live-any-window --timeout 3000 --out build/pc/libsnd-bgm` (headless, interpreter, 726 s of wall time; local, `build/`
only). The route, every moment a CD-request anchor (`cd:N+K`, the same game event on both sides): the title menu (cursor down twice, CROSS
into the Options screen, two moves there, TRIANGLE back, up twice, START), New Game, the first stage left idle for about 190 s of
`m_op01b.sep` sequence 0 (`SsSepOpen(0x8013B000, 4, 2)`; three loop rewinds), the pause screen opened and closed, then SELECT+START held
past the game's 0x3D count (`Game_check_soft_reset`, the soft reset): `func_8001B33C` stops the score, the banks reload, the boot intro and the
title come again, and New Game reaches the first stage again, where `Sound_command_start_sep` closes the slot's SEP and opens and plays it again;
the run ends 65 s into that second play. All 17 presses went down and up on Redux, as on the PC (`pc_game --press-file`, the same file).

Two Redux limits were met and worked around in our scripts (`docs/emulator.md`): the libsnd and frame probes now register their
`GPU::Vsync` listeners through `vsync_rotate.lua` (the first attempt died of Redux's Lua stack leak at vsync ~21,800), and the boot
smoke's LIVE state no longer fails when the window word leaves the first stage under `--live-any-window` (the second attempt ended at
the soft reset; the heartbeat is asked for only while the stage is up).

**S21** compares R5 with the live game: `tools/pc/libsnd_live.py --bgm build/pc/libsnd-bgm/live.log build/pc/libsnd-bgm/libsnd.json`,
the live log from `pc_game --press-file config/pc_r5_bgm.press --trace-sound --trace-state --audio-wav ...` (`tools/pc/libsnd_bgm.py`
runs both; `make pc-libsnd` runs it after the default recordings and SKIPs it without R5). Frame 0 is each `SsSepOpen` of the score on
its side; the score's voices are 0..14 (`SsSetReservedVoice(15)`).

How the comparison works (m7-sndbgm1 r2, after the r1 review). The **timetable** comes from the score itself: sequence 0 of
`m_op01b.sep` (from the opened bank's bytes, read through `seq_build`'s SEQ form; resolution 48, tempo 400,000, so 2 MIDI ticks a sound
tick, rounded up), its key-on ticks and its loop (CC99 20 + CC6 127 = forever, CC99 30 the loop end, 3,072 sound ticks a pass). Each side
is placed on it by its measured phase: Redux keys a group at frame = score tick + 1 (each play's first chord + 2, rule T), the live
sequencer key lines at vblank = tick + 1; a key-on group off its side's phase fails, and so does a live phase other than Redux's.
**Rewinds**: each loop end of the timetable inside the window (Redux's boundary, derived from the score's delays, since Redux records no
rewind event) against the live `snd rewind` markers, one to one in score ticks; a displaced, missing or extra marker fails, and so does
one of another access or sequence. **Voices**: the groups are paired by score tick, the notes of each group matched by identity (start,
pitch, ADSR), and a note counts as on Redux's voice only when the same note got the same voice (a chord with two notes swapped between
two voices no longer scores as equal). Every group's differences carry a rule; a difference from the same state (rule E) passes only
when `config/pc_libsnd_bgm_voices.yaml` lists it exactly (play, score tick, each note's voice on both sides), and a listed line that did
not occur fails. The stage change compares `_SsSndPlay_8007013c`'s arguments (access, sequence: the stop's target), the pause SE its
effective key on (the lib key write after the game's `SpuSetKeyOnWithAttr` on Redux, the live `in=0` key line: the voice mask and each
voice's start, pitch, ADSR and volumes). Redux's press events come from the recording: a capture made since r2 carries them in the JSON
(`frame_log`, with frame.log's sha256), and R5 itself (recorded in r1) is checked against its own pass clock (each of the 34 events
inside its pass, the endpoint at pass 21,000 = the last + 1); a frame.log from another run is a setup error.

| acceptance | r1 figure | r2 figure |
|---|---|---|
| the loop rewind on Redux's tick (±0) | the first key on after each live marker on Redux's tick | play 1: the timetable's loop ends at score ticks 4,441, 7,513, 10,585 (Redux frames 4,442 / 7,514 / 10,586 from the open), live markers 1, 2, 3 at the same score ticks: **3 of 3 on Redux's tick (+0)**, none missing or extra; play 2 has no loop end in its 65 s. The bank replay of R5 (`libsnd_check.py`) agrees: rewinds at native ticks 13,854, 16,926, 19,998, each +0 |
| score key ons on Redux's voice (≥ 65 %) | 4,952 of 5,056 (97.9 %) by voice per group | **4,947 of 5,056 (97.8 %)** by note identity: play 1 3,838 of 3,925 (r1 3,842), play 2 1,109 of 1,131 (r1 1,110). The 5 fewer are the 5 seven-voice chords below: two of their notes moved, which r1 counted as one voice. Groups 1,547 + 459, all on their side's phase (0 off), each play's first chord one frame later on Redux (rule T). Bank replay: 4,955 of 5,059, +0 ×5,055, −1 ×4; SE 148 of 148 |
| each class of mismatch attributed | A ×5, B ×74; 19 same state printed | A ×5, B ×74, T ×2, nothing without a rule; **19** groups from the same state, all listed exactly in `config/pc_libsnd_bgm_voices.yaml` (rule E, group 9's class below), 0 unlisted, 0 stale; **60** from a state left different (rule B) |
| close/reopen on the stage change | 29 calls equal (the stop's arguments not compared) | the 29 score and bank calls from the first stop to the reopen equal in order and arguments, `_SsSndPlay_8007013c` now with its stop target (access 0, sequence 0 on both sides, ×7) |
| the pause menu's calls equal | 1,358 calls equal by name (the SE's key on not compared) | press 12's down to press 13's release plus 30 passes (Redux passes 10,398..10,736, live 10,402..10,740): 1,358 calls each, equal in order and arguments, and the SE's effective key on equal: mask 0x100000 (voice 20), start 0x174E0, pitch 0x5CE, ADSR 0x80FF / 0x1FC0, volumes 0xF1D / 0xF3C |

**r3** (m7-sndbgm1 r3, after the r2 review) closes four ways a wrong run could still pass:
- **Every live rewind marker is assigned.** Each play's live interval runs from its open to the next stop (or the run's end); a marker
  the play's comparison window does not consume fails, with its place: between two plays (the stop at vblank 22,137 and the reopen at
  38,093), before the first open, or inside a play but past the compared window. r2 dropped such a marker and passed.
- **A cascade must reach its voices.** The voice states before each group are kept per side as the allocator sees them: a voice keyed
  on holds its note (identity and key-on tick); a key off turns that into the release it follows (ADSR, key-on and key-off ticks), so
  a different note keyed off on both sides at once no longer counts as different. A group's moves (a note keyed on both sides, on
  another voice) pass as rule B only when they reach a voice whose state differed: with every other voice in the same state, two sides
  that pick different voices must pick at least one of the differing ones, and each move explained so widens the set for the group's
  next notes (a fixpoint, the order inside a group being unknown). A move that reaches none is its own cause, like a same-state one:
  listed exactly in `config/pc_libsnd_bgm_voices.yaml` or a failure. r2 passed every group after the first difference as B (its maps
  kept the last keyed note forever), so the review's swap of voices 1 and 2 at live vblank 42,007 passed; it now fails.
- **The pause SE needs its voice records.** Each effective key on must carry one voice record for every voice of its mask, on each
  side, before the registers are compared (r2 compared an empty record list with an empty one).
- **R5 is bound by digests.** A recording made before the JSON bound frame.log is taken only when
  `config/pc_libsnd_bgm_recordings.yaml` names the pair (the sha256 of the JSON and of frame.log; R5's pair is listed), and then still
  on its own pass clock. A moved press stamp that stays inside its pass (press 12 down at pass 10,399, frame 22,329) was taken by r2;
  it is now a setup error. `redux_libsnd.py` publishes frame.log and the JSON together: both are written whole into a private
  directory inside `--out`, fsync'd, then renamed into place, the JSON last; a failed write replaces nothing, and a cut between the
  two renames (a new frame.log beside the old JSON) is refused by the reader through either binding.

r3 figures on R5 (r2 → r3): rewinds **3 of 3 on Redux's tick → 3 of 3** (no marker outside a window: R5 has exactly the three);
key ons on Redux's voice **4,947 of 5,056 → 4,947 of 5,056** (97.8 %); groups on other voices 79: from the same state **19 → 19**,
rule B **60 → 55**, and **5** on voices the earlier difference does not reach, now listed (24 lines): Redux voice 5 against native 3 at
score tick 3,097 and every 3,072 ticks (6,169, 9,241, 12,313; play 2's 3,097), 60 ticks after the seven-voice chord of tick 3,037,
whose voices 4, 6 and 8 still differ then; neither 3 nor 5 is one of them. They are the 768-tick shape below at the five places r2's
list skipped; so it now occurs 19 times (play 1 ×15, play 2 ×4), every place it is due. The pause: 1,358 calls each, equal, and the
SE's voice 20 recorded on both sides. No native defect found; `libsnd_seq.c` is unchanged. The review's four mutations of the real R5
inputs each fail now (a marker at live tick 23,000; voices 1 and 2 swapped at vblank 42,007; the pause SE's voice record removed on
both sides; press 12 down moved to pass 10,399).

The plain replay of R5's returns: 19,501 equal, 146 `SpuGetKeyStatus` acknowledged (`config/pc_libsnd_bgm_acknowledged.yaml`, the
known replay class: the replay cannot feed the key shadow).

**The 24 own-cause differences** (19 in r2). Two shapes, at fixed places of the score (score ticks; Redux keys them a frame later): Redux
keys voice 5 where native keys 3 (score tick 1,561 and every 768 ticks: 2,329, 3,097, 3,865, 4,633, ... 19 times; r2 had 14, the five at
3,097 + 3,072k counted as rule B), and in the seven-voice chord of
score tick 3,037 (each loop pass: 6,109, 9,181, 12,253; play 2's 3,037) two notes land elsewhere: the note Redux keys on voice 8 goes to
native voice 4, and the one Redux keys on voice 6 to native voice 8 (r1, comparing voice sets, saw one voice: Redux's 6 against native's
4). In every one, the voice native takes holds a note whose sample has already ended on a code-1 block (psx-spx "Force Release and set
ADSR Level to Zero"), so native sees level 0 there: voice 3's note of VAB 4's fifth sample (pitch 0xDCC) ends at block 1,541, 68 vblanks
after its key on (+1,534 for the note keyed at +1,466, keyed off by the score at +1,561); voice 4's (the same sample at pitch 0x1D3D,
held, no key off) ends 4 ticks before the chord. Native, with voices 3 and 5 both at 0, takes the older key on (3); with voice 4 at 0,
steals it (rule A's lowest envelope). Redux's library reads the level its ENVX register reconstructs from the key on and the ADSR, which
ignores the sample end (R1, group 9 above): voice 3 just keyed off from sustain, voice 4 still sustained, so it takes 5 and steals 6.
This is group 9's Redux-against-psx-spx deviation, already acknowledged; native keeps psx-spx, as ruled there (E3, the other choice, is
the user's). No native defect was found in S21 (r1 or r2), so `libsnd_seq.c` is unchanged.

What remains: the 79 groups above (24 of group 9's class, listed; 55 rule B, each reaching a voice an earlier difference left
different), each play's first chord a frame later on Redux (rule T).

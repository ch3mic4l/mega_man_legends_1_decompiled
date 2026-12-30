# D9 plan: native libsnd/libspu over one software SPU

D9 was decided on 2026-11-05 as option C of `docs/sound-d9-study.md` (`docs/PLAN.md`, D9). This file breaks the study's
steps 1–5 into tasks a single lane can do. Each task lists its files, the evidence it must leave and its test. The
study holds the reasons and the measured facts. This plan only orders the work.

Rules that hold for every task:
- The HLE is written only from public formats (VAB/VH/VB, SEQ/SEP, SPU ADPCM, ADSR; psx-spx "SPU") and from black-box
  observations in PCSX-Redux (`tools/pc/redux_libsnd.py`). The original library's asm, the Sony SDK, the Redux source and
  ChrisNonyminus/mml1 code are never read or paraphrased.
- Git never holds game bytes, traces, audio, RAM dumps or SPU RAM. Test fixtures are synthetic: hand-built ADPCM blocks
  and a hand-built VAB/SEP/SEQ in the public formats. Comparisons against the user's disc run locally and write to
  `build/` only.
- The two D-M7 contracts stay green the whole time (`docs/PLAN.md`, D-M7): `SsVabOpenHeadSticky` returns the id, and
  `SsVabTransBodyPartly` returns -2 and then the id. `make pc-libsnd` must not regress past its acknowledged list.
- A dry render is labeled "no reverb" wherever its output is compared or played, until task S13 lands.
- `make check` (the PS1 side is untouched), `make pc-check`, and the local suites `make pc-test` /
  `make pc-san-test` (farm retired 12-01; nice, at most -j16, parked as `servbot job launch --kind local`) on the final tree of every task that touches code.

## Module layout

```
src/pc/spu/        the shared software SPU (no libsnd/libspu knowledge)
  spu.h            the narrow voice interface (below); the only header the libraries include
  spu_ram.c        512 KiB sample RAM, transfer writes with the observed rounded DMA span
  adpcm.c          SPU ADPCM: 16-byte blocks, 28 samples, filters 0-4, loop start/repeat/end flags
  voice.c          24 voices: pitch counter, 4-point interpolation (psx-spx), key on/off, ENDX
  adsr.c           the envelope: attack/decay/sustain/release, linear/exponential, ENVX
  mix.c            voice volume (fixed and sweep), main volume, clamping, 44,100 Hz s16 stereo
  reverb.c         the reverb unit (S14; docs/sound-d9-reverb.md); S1-S13 a stub that stored the settings
src/pc/psyq/libspu.c   the direct-voice API over spu.h (raw attributes, key on/off, status, transfers)
src/pc/psyq/libsnd.c   the VAB tables, SEP/SEQ parser, sequencer, voice allocation; reaches the SPU only via spu.h
src/pc/runtime/clock.c the sound tick (one virtual timeline for the sequencer, the voices and XA)
src/pc/sdl/audio.c     the SDL3 output stream (or a WAV file, headless)
src/pc/sputest/        pc_sputest: the core's synthetic vectors (exact PCM)
src/pc/sndtest/        pc_sndtest: the API replay (it exists; it grows key/voice/EOS comparison)
```

The voice interface (`spu.h`) is the boundary between "what to play" (libraries) and "how it sounds" (core):
`pc_spu_reset`, `pc_spu_write(addr, src, n)` / `pc_spu_read`, `pc_spu_voice_set(v, const PcSpuVoice *)` (volume L/R,
pitch, start address, repeat address, ADSR1/2), `pc_spu_key_on(mask)`, `pc_spu_key_off(mask)`, `pc_spu_voice_state(v)`
(ENVX, ADSR phase, ENDX bit), `pc_spu_main_volume`, `pc_spu_reverb_set` (stored only), `pc_spu_cd_input(frames)`
(XA PCM in), `pc_spu_render(out, nframes)`. Every sample address is a `u32` SPU byte address checked against 512 KiB.
No host pointer goes into `ps1ram`, and the core never reads `ps1ram`.

## Clock tie-in

- One timeline: the runtime clock's 9,000 ticks/s (`src/pc/runtime/clock.h`). The sound side keeps a 49/10 fractional
  accumulator (44,100 / 9,000), so one vblank is exactly 735 frames and no drift builds up. Rendering advances to each
  API event's tick before the event is applied, so an attack is never lost at a frame boundary.
- The sequencer tick (`SsSetTickMode(1)`, nominal 60/s) runs once per vblank, after the game's vsync callback and before
  the next game-loop poll (the measured order: callback, then the off/on maintenance pair). It is a clock hook. It does
  not replace `VSyncCallback(Frame_vsync_cb)`. The voices render even when game callbacks are suppressed
  (`clock.c:83-90`). Whether the sequencer tick is skipped or coalesced while callbacks are suppressed is an
  observation (S2), not an assumption. S2 found that the sequence advances once per `SsSeqCalledTbyT` call: 10 skipped
  calls shift every later event by exactly 10 vblanks, with no catch-up (study, "Fixture observations").
- Queued key-off (`SsUtKeyOffV`) reaches the voices at the next maintenance tick, as observed. It is not applied at the
  call.
- XA: the drive's sink already delivers `CdMix`-processed stereo (`src/pc/cd/xa.c:197-201`). S6 resamples it from
  37,800/18,900 Hz to 44,100 Hz on the same accumulator and feeds `pc_spu_cd_input`. `CdMix` is not applied twice, and no
  global mono is added. The standalone `pc_xaplay` keeps its own stream.
- The exact-60-Hz convention stays (D9 default). A console-rate clock is a separate decision.

## SDL3 output

`src/pc/sdl/audio.c` opens one `SDL_OpenAudioDeviceStream` (44,100 Hz, s16, stereo), as `pc_xaplay` does. The
game thread renders from virtual time into the stream at each vblank, and the device only drains. When the device runs
dry, it plays silence, and virtual time does not wait. `--no-audio` and headless runs open no device. `--audio-wav FILE`
writes the same render to a WAV under `build/`, and those WAVs never go into git. The device does not push the
emulation forward and never paces the game.

## Tasks

| # | Task | Files | Exit evidence | Test | After |
|---|---|---|---|---|---|
| S1 | **snd-probe1**: probe all 36 names, frame per call, SPU key/voice shadow, SEQ replay cases, the game-over capture | `redux/libsnd_probe.lua`, `tools/pc/redux_libsnd.py`, `tools/pc/libsnd_check.py`, `src/pc/sndtest/sndtest.c` | `libsnd 2` logs; the game-over transition recorded twice, run-to-run equal | `tests/test_redux_libsnd.py`, `tests/test_libsnd_check.py`, `pc_sndtest` | - (this task, m7-d9snd1) |
| S2 | **snd-probe2**: original-library fixtures in Redux: one synthetic public-format SEQ (probe-only poke), repeats 0/1/2, stop vs pause vs close, ADSR/status fixtures (status 0/1/3), the tick across a suppressed vblank | `redux/libsnd_probe.lua` (fixture mode), `tools/pc/redux_libsnd.py` | an observation table in `docs/sound-d9-study.md` with run-to-run agreement | synthetic-fixture builder tests | S1 |
| S3 | **spu-core1**: sample RAM, transfer span, ADPCM decode, 24 voices, pitch counter, interpolation, ENDX, key on/off | `src/pc/spu/{spu.h,spu_ram.c,adpcm.c,voice.c}`, `src/pc/sputest/` | `pc_sputest`: exact PCM for each filter/shift/loop flag, a pitch sweep, loop restart at the repeat address | `make pc-test` gains `pc_sputest` | - |
| S4 | **spu-adsr1**: the envelope (all rates, linear/exp, sustain level, release), ENVX, the phase | `src/pc/spu/adsr.c` | per-rate step counts and levels from psx-spx in vectors; status inputs for S8 | `pc_sputest` | S3 |
| S5 | **spu-mix1**: voice and main volume (fixed, sweep), clamping, the reverb stub, `pc_spu_render` | `src/pc/spu/{mix.c,reverb.c}` | an exact stereo render of a two-voice vector; the reverb mode is stored and has no effect. **Wired** (`snds5adapt1`): `pc_game`'s sink renders it, feeds the CD queue and ticks the sequencer (`docs/pc-port/clock-and-pad.md`, "Sound output (D9 S7)"); the game volumes and the CD volume since `libspu1` (S8); waits: reverb (S14) | `pc_sputest`; `pc_selftest` (`audio_sink_test.c`) | S3 (∥ S4) |
| S6 | **snd-clock1**: the sound tick in `clock.c`, the 49/10 accumulator, the post-callback sequencer hook, XA into `pc_spu_cd_input` | `src/pc/runtime/clock.c`, `src/pc/cd/xa.c` (sink only) | 1 virtual hour = 158,760,000 frames exactly; the hook order is checked | `pc_selftest` cases | S5 (an interface stub is enough) |
| S7 | **snd-sdl1**: the SDL3 stream, `--no-audio`, `--audio-wav` | `src/pc/sdl/audio.c`, `src/pc/game/pc_main.c` | the headless WAV length equals virtual time × 44,100; no device when headless. Its sink is the S5 adapter since `snds5adapt1` (audible since `libspu1` (S8) sets the main and CD volumes) | `pc_selftest` (WAV header/length; `audio_sink_test.c`) | S6 |
| S8 | **libspu1**: raw voice attributes, `SpuSetKey`, `SpuGetKeyStatus` from S2's table, transfers, reservation, reverb setters (stored), all through `spu.h` | `src/pc/psyq/libspu.c` | the direct-SE replay matches S1's `key`/`voice` lines (masks, sample addresses, pitch, ADSR) | `pc_sndtest` direct-voice cases. **Done (`libspu1`)**: attributes by field mask, `SpuSetKey`, the key shadow (`SpuGetKeyStatus` 0/1), `SsSetMVol`, `SsSetSerialVol` (new `pc_spu_cd_volume`), reverb setters stored; waits: S2 (status 3, the field-bit and volume-scale fixtures), S11 (mono fold, sharing voices with the sequencer), S14 (the reverb effect), S12 (replayed statuses: 85 acknowledged) | S3, S4, S2 (status) |
| S9 | **libsnd-vab1**: VAB head/body parse with bounds checks, sample bases, the -2/id contract, the rounded copy span, `SsUtGetVagAddr`, close/reopen | `src/pc/psyq/libsnd.c` | the 92 recorded `SsUtGetVagAddr` results and 634 part counts reproduce; synthetic VAB edge cases (first/last/invalid sample) | `pc_sndtest` with a synthetic VAB | S3 |
| S10 | **libsnd-seq1**: SEP/SEQ parse, open/play/close (`SsSeqStop` is not linked in the EXE; pause/resume is **unresolved**: S2's `b_pause` called `SsSeqPlay` mode 0 at t=8 as an experiment, and voice 0 still keyed on at t=16, before the mode-1 call at t=38, so mode 0 is not shown to pause, nor mode 1 to resume or restart; S10 implements no mapping until a fixture tells them apart), access numbers, tempo accumulator, running status, notes → tone by key range → `spu.h` voices, controllers 7/10, program change, bend, end of track, repeats, `SsIsEos` | `src/pc/psyq/libsnd.c` (`libsnd_seq.c` if it grows past ~600 lines) | synthetic SEQ/SEP event vectors and S2's fixture table; `m_gover.sep` seq 0 runs 89 events and ends near 7.31 s (local, not in git) | `pc_sndtest` synthetic SEP/SEQ | S9, S2 |
| S11 | **libsnd-alloc1**: voice allocation inside the 0x7fff reservation, priority and stealing, release tails, queued `SsUtKeyOffV`/`SsUtKeyOnV` | `src/pc/psyq/libsnd.c` | allocation matches S1's `key` lines on the scripted SE path and the game-over capture | `pc_sndtest` allocation cases. **Implemented (`libsndalloc1`); rules measured and corrected in `m7-sndalloc2` (`docs/sound-d9-alloc.md`, rule A and "Results")**. Allocation only below the reservation; the lowest free voice first [M]; a releasing voice is free only at level 0 [P]; the voices `SsUtKeyOnV` holds and every queued key on/off are never taken; when full, rule A [M]: the lowest envelope, then the older key on, then the lower index, voices keyed in the same tick last; with no candidate the note is dropped; layered tones each take a voice while another candidate exists (with none, rule 3 can take the note's own earlier tone [?]); `SsUtKeyOnV`/`SsUtKeyOffV` queued to the next tick, the later request of a voice cancels the earlier; `SsUtKeyOffV` of a sequence's voice ends that sequence's ownership. Current figures (game-over capture replay, on the corrected banks of `m7-sndgover2`: the old replay copied the VAB's sector pad into SPU RAM): the jingle's 14 of 15 key-on groups and 37 of 38 key ons on Redux's voices; SE key ons 384/384; score key ons 1,273 paired, 824 on the recorded voice. Live (`libsnd_live.py`, with r2's same-tick rule): 37 of 38 key ons on Redux's voice, 1 of 15 groups on other voices, the same group as the replay. The scripted SE path: SE key ons 88/88, score key ons 58 of 81 on the recorded voice. What remains: group 9 [?], `docs/sound-d9-alloc.md`, "Group 9" (voice 7's sample has ended on a mute block; the capture has no ENVX to say why Redux passes over it). A4a's correction (the 16th note of one tick takes voice 0) landed in `m7-sndalloc2-r2`. Open [?]: tone priority, a 17-note overflow in one tick. Waits: an ENVX/ENDX observation of voice 5 around ticks 15036-15037 to settle the end-mute attribution; S2 fixtures for the [A] choices left (the hold of an `SsUtKeyOnV` voice, a key on/off pair in one tick, the mono fold of `SsSetMono`) | S8, S10 |
| S12 | **snd-replay2**: `pc_sndtest --replay` with local bank/SEP bytes from `extract/`; compares key events, voice attributes and the EOS frame; lists the S11 allocator's voice choices against the captured key ons (scripted SE path and game-over), each mismatch attributed to an allocation rule, which closes S11's acceptance; `make pc-libsnd` becomes the real-sound acceptance | `src/pc/sndtest/sndtest.c`, `tools/pc/libsnd_check.py` | the game-over replay: same call order, same keyed voices/sample addresses, EOS at the recorded vsync (±0, or a listed reason) | `make pc-libsnd`. **Implemented (`sndreplay2`); game-over replay run (`snd-gameover1`)**: `pc_sndtest --replay IN OUT --bank DIR --trace FILE` (`load`, `tick`, `eos` lines; synthetic cases in `pc_sndtest`), `libsnd_check.py`'s bank replay, which judges (tick masks, SE voice, start address and pitch register (`attr ... START WANTPITCH`), key-event start address and pitch, the EOS transition at the recorded tick; unlisted differences fail, `bank:` entries in the yaml with an exact count, a digest of the value-bearing identities (position plus both sides' masks or values) and reason, `--bank-diagnostic`); on the scripted recording: SE key ons 88/88, score key ons 81 recorded / 81 native, 58 on the same voice (46 before `m7-sndgover2` corrected the replay's banks), native one hook earlier (79) or two (2), contradicting S10's zero-delta [A] (open, blocked on a frame-numbered capture: the game-over capture did not settle it; 161 tick differences acknowledged); the plain smoke's 2 differing ticks are the library's key offs (0xFF0000, 0xFFFFFF) with no score playing, which native does not write (acknowledged, cause unknown, not the [A] phase); neither of those recordings reaches an EOS. The game-over capture (local, not in git; `snd-gameover1`): 25481 calls and 13951 ticks replayed, 0 unexpected bank differences; `m_gover.sep` (1 record) and `m_op01b.sep` (2) both load at 0x8013B000 in bank 4, so KNOWN_SCORES is keyed by address, bank and record count; the jingle's natural end is polled in ticks (13807, 13809] and native ends at 13808 (±0); the stage music's end is one tick late (13286 against (13281, 13285]), the same open first-event phase; the plain (no-tick) replay's 73 `SsIsEos` differences (frames 15329-15471) are that replay having no sequencer ticks | S11, S7 |
| S13 | **snd-gameover1**: the milestone in `pc_game`: the jingle plays and the wait ends without Start; a WAV labeled "no reverb"; the user's listening check | `src/pc/game/`, `docs/pc-port.md` | the play path reaches game over and leaves it with no Start press, at the Redux EOS frame; the user listens | the play-path farm run. **Pending (`snd-gameover1`, `sndgover1-r2`, `sndgover2`): only the user's listening check is left**. Met: the jingle starts at the playback transition (`SsSepOpen` and `SsSepPlay` at the end of step 2, vblank 13,679), the EOS (step 4 → 5) comes 440 vblanks later, against the Redux EOS 440 frames after its `SsSepOpen` (±0; the step-4 wait itself is 402); no Start; a farm play-path run with no missing function leaves GAME OVER. The live call and key comparison (`pc_game --trace-sound`, `tools/pc/libsnd_live.py`; figures in `docs/sound-d9-alloc.md`, "Results"): the score calls and their order equal, 38/38 key ons, 37 on Redux's voice; rules A, B, P, R and K are resolved [M]. Recorded, no change: group 9 [?] (1 of 15; live and corrected replay agree, the capture cannot prove the rule); the bank-transfer pacing L (4 of 30 frames differ by one sector; the WAV is silent over the transfers, so it cannot be heard; `docs/sound-d9-alloc.md`, "Bank-transfer pacing"). Not met: the listening check is the user's; the WAV command in `docs/pc-port/libsnd-libspu-stubs.md`, "Game-over jingle (D9 S13)" | S12 |
| S14 | **snd-reverb1** (after the first slice): the reverb workspace and delay lines (psx-spx), then a wet comparison | `src/pc/spu/reverb.c` | the label "no reverb" is dropped only with a measured comparison. **Implemented, unmeasured (`sndreverb1`)**: the unit, per-tone EON, vectors against `tools/pc/spu_reverb_ref.py`; no capture holds wet audio or the reverb registers' values, so the render is labeled "reverb unverified". Waits: the Redux recording (`docs/sound-d9-reverb.md`, "The Redux recording needed") | `pc_sputest` vectors; `pc_sndtest` | S13 |

These tasks can run in parallel:
- S2 (Redux tooling, local) can run alongside S3–S7 (core and clock, no Redux).
- S3 is the root of the core. Once S3 lands, S4 and S5 can run at the same time (they touch different files).
- S9 needs only S3's `spu_ram`, so it can run alongside S4–S7.
- S6 and S7 can start on an interface stub of `pc_spu_render` once `spu.h` is fixed by S3.
- S8, S10 and S11 meet in the voice interface, so they stay in this order.
- S12 and S13 go last.

Two lanes are enough. Lane A takes the core (S3, then S4/S5, then S6, then S7). Lane B takes the observations and the
libraries (S2, then S9, then S10, then S8, then S11). S12 and S13 merge both lanes.

The budget is the study's: 5–8 days for the first dry slice (S1–S13) and 12–20 days in all.

## After S14: gaps, evidence and S15.. (approved 2026-11-10)

Task `m7-sndnext1` (2026-11-09). This section was written as a proposal; **the user approved S15–S23 and the recordings R1–R5 on
2026-11-10** ("Questions for the user" below, with the answers). The figures come from the code on master 513f532d6 and from the local captures (`build/pc/libsnd/libsnd.json`,
the plain smoke; `build/pc/libsnd/libsnd-sep.json`, the scripted route to pass 7700; `build/pc/libsnd-gover.json`, the game-over
route). Counts are game-side calls (`from=game`). No new run was made except `tools/sound_census.py`, which prints metadata only.

### Inventory: the 36 entry points and what `pc_game` does with them

The study's census (`docs/sound-d9-study.md`, "What the game calls") has 36 entry points at 43 call sites in main, none in the
overlays. Native code exists for all 36 (`src/pc/psyq/libsnd.c`, `libsnd_seq.c`, `libspu.c`), and `SsUtKeyOnV` is extra (the
game never calls it). **30 of the 36 are reached** in at least one capture. The 6 that are not reached in any capture are
`SsSeqOpen`, `SsSeqPlay`, `SsSeqClose`, `func_80070114`, `func_80070634` and `SsSetMono`. The first five belong to the SEQ slot
(the slot's mode byte is 0: `Sound_command_start_sequence`, the `mode == 0` arms of `Sound_command_start_sep`, `Sound_mixer_step` and `func_8001B33C`), and
**the disc holds no SEQ file** (`sound_census`: `SEQ occurrences=0`), so with the disc's data no SEQ slot can open. `SsSetMono` runs
only with the game's mono option (`Game_sound_mono`), which no capture sets.

| class | entry points (game calls: plain / pass 7700 / game over) | `pc_game` today |
|---|---|---|
| start-up | `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsStart`, `SsSetSerialAttr`, `SpuSetEnv` (1 each in every capture) | record only (`SsSetTableSize` sets the access limit) |
| per-frame volumes and fades | `SsSetMVol` 642 / 7,699 / 6,899; `SsSetSerialVol` 386 / 6,375 / 3,868; `SsSetStereo` = `SsSetMVol`; `func_80070694` 0 / 299 / 2,416 | **plays**: main volume, CD input volume and score gain reach the SPU ([A] scales and gain law) |
| bank loads | `SsVabOpenHeadSticky` 7 / 7 / 9; `SsVabTransBodyPartly` = `SsVabTransCompleted` 634 / 634 / 774; `SsVabClose` 3 / 3 / 5 | **plays**: banks copied into SPU RAM, the D-M7 contracts kept |
| direct SE | `SsUtGetVagAddr` = `SpuSetKeyOnWithAttr` 4 / 88 / 384; `SpuGetKeyStatus` 4 / 88 / 414; `SsUtKeyOffV` 4 / 4 / 15; `SpuSetKey` 0 / 1 / 2 | **plays** (SE key ons 384/384 in the game-over replay) |
| SEP score | `SsSepOpen` 0 / 1 / 2; `SsSepPlay` 0 / 1 / 2; `SsIsEos` 0 / 299 / 2,617; `_SsSndPlay_8007013c` 0 / 0 / 2; `SsSepClose` 0 / 0 / 1 | **plays** (S10/S11; the jingle's EOS ±0) |
| SEQ score | `SsSeqOpen`, `SsSeqPlay`, `SsSeqClose`, `func_80070114`, `func_80070634`: 0 everywhere | native, never reached (no SEQ on the disc) |
| voice reservation | `SsSetReservedVoice` 1, `func_80070974` 1 | reservation kept; `func_80070974` record only |
| reverb | `SsUtSetReverbType` 2, `SsUtReverbOn` 2, `SsUtSetReverbDepth` 1, `SsSetRVol` 1 | **plays**, unmeasured (S14: "reverb unverified"); `SsUtSetReverbDepth` record only |
| mono | `SsSetMono`: 0 everywhere | record only: no mono fold |

Sound requests reach these calls through the queue (`func_8001A008`, non-positional; `func_8001A050`, positional, used by the
stage actors) and the per-frame step `Sound_frame_step` (study, "How a game event reaches those calls"). The fades are the game's own:
`func_8001AE6C` steps four fade values, and `Sound_mixer_step` applies them every frame through `SsSetMVol`, `SsSetSerialVol` +
`CdMix` (the XA level and its mono/stereo routing) and `func_80070694`. The end of the XA fade queues `Cd_enqueue_2(0, 1, 0)`. So
fades run in `pc_game` today with no library work of their own.

### What is missing, by area

**(a) Title and menu sound effects.** The title makes no sound call. The menu keys 2 direct SEs in the plain smoke, and the
scripted route keys 88. Both go through `SpuSetKeyOnWithAttr`, which plays today (88/88 and 384/384 key ons). What is left: the
one `SpuGetKeyStatus` result of 3 (1 of 88; ENVX and status are unmeasured, `docs/pc-port.md`, the stubs table), which decides
whether a lower-priority SE loses; the scales of `SsSetMVol` [A]; and the user's listening check. No capture records the
menu with cursor moves, confirm and cancel.

**(b) Stage BGM.** Every score is a SEP: 75 SEP occurrences hold 125 sequences, and 113 of them loop through CC99 markers with an
infinite count (`sound_census`). The sequencer implements the CC99/NRPN loop (`libsnd_seq.c`, the controller 99 and 6 cases),
tempo meta events (none on the disc) and several tracks per SEP. Measured so far: only the first stage's `m_op01b.sep` sequence 0,
and only in the game-over capture, where it plays from vblank 10,499 to the stop at 14,805 (4,306 vblanks, 71.8 s). Its linear
length is 8,882 ticks at 400,000 µs per quarter and resolution 48, i.e. 74.0 s, with the loop start at tick 2,738 (22.8 s). **So no
capture reaches a loop rewind.** Its key ons: 1,273 paired, 824 on Redux's voice (65 %, `docs/sound-d9-alloc.md`). The [A] first-event
phase is open: native is one hook early on 79 of 81 score key ons in the scripted route, and the stage score's end is one tick late
in the game-over replay. Also open: the [A] gain and pan laws, bend rounding and the default controllers (S2 leftovers). The bank loads
from disc work for the 9 opens recorded. The other 173 VAB occurrences and 74 SEP occurrences have never gone through the native parser
(`sound_census` checks the formats in Python, not in `libsnd.c`). (S16 has since run all of them through it: "S16 census figures".)

**(c) XA.** The game streams XA at the door scene on the play path: `CdControlB` Setmode, Setfilter, Setloc, ReadS from the loader
`Cd_state_read_range` (`docs/pc-port.md`, "Buffer phase", item 7). The drive model already routes a real-time audio sector that passes the
filter to the XA sink (`cd_drive.c`, `xa_to_sink`). The decoder is sample-exact against the Python reference (`make pc-xa`), and S6's
resampler and the sink's `cd_input` exist. **What is missing:** `pc_game` installs no XA sink. Only `pc_xacheck` calls
`pc_xa_sink_init`, so the game's XA sectors are dropped and the door scene is silent. The join is `pc_xa_sink_init(&sink, NULL,
pc_xa_to_sound, &resampler)` and `pc_xa_sink_install` next to `pc_audio_install` in `src/pc/game/pc_main.c`. It should come with
counters on the exit line (`xa_to_sink`, CD frames in, `cd_dropped`). `pc_xaplay` keeps its own stream.

**(d) Fades, pause and resume.** The fades are game code (above) and run today. **Pause/resume as a library mode is not needed by the
game:** both play sites pass mode 1 (`Sound_command_start_sequence`, `Sound_command_start_sep`: `SsSeqPlay(acc, 1, r)`, `SsSepPlay(acc, seq, 1, r)`), so
S10's unresolved mode 0 is never called. The game's only player controls are the stop pair and the volume pair. The stop is measured
in the game-over capture: `SsIsEos` goes from 1 to 0 at the vblank of `_SsSndPlay_8007013c` (14,805), and the game closes the access
after it. Whether the game's pause menu does anything to sound is not recorded. The guess is volume or nothing, since there is no other
call to make it with; R5 below records it.

**(e) SDL output.** The game thread renders 735 frames per vblank into a 100 ms ring (`PC_AUDIO_QUEUE_CAP_FRAMES` 4,410). A full
ring drops the newest frames. `--window` paces the video at exactly 60 Hz from the host clock (`video.c`), and when it runs late it
restarts the interval from now. So a slow frame falls behind the audio device, and the device runs dry. That case is not counted
today: the exit line has frames, drops and device frames but no underruns. Latency is up to the cap (100 ms), and the drift between
the host clock and the device clock is unmeasured. Nothing here needs Redux. It needs an underrun counter, a measured run (an SDL
dummy audio driver, or the user's window) and one decision: the device stays a drain (today) or paces the game. The question is
asked below.

**(f) Other users of the SPU or its clock.** None found. The game code has no SPU register access and no `SpuSetIRQ` or `SpuRead`.
The CD command inventory (`docs/pc-cd.md`, "What the game uses") has no CD-DA `Play`, and Setmode bit 0 (CDDA) is refused. The memory
card goes through the BIOS-call HLE on the vblank clock, not through the SPU.

### Steps S15.. (S15–S23 approved 2026-11-10)

| # | Task | Content | Files | Acceptance | Test | After | Days | Redux |
|---|---|---|---|---|---|---|---|---|
| S15 | **snd-xa1** (implemented: `m7-sndxa1` r1, dispatched by the orchestrator under D9; r2 (review P2): the XA resampler is psx-spx's 25-point zigzag interpolation, 37,800 / 18,900 Hz, mono and stereo, CdMix after it; `docs/pc-port.md`, "XA into the sink", "XA in `pc_game`") | install the XA sink in `pc_game` (above) and add the XA counters to the audio exit line | `src/pc/game/pc_main.c`, `src/pc/sdl/audio.{h,c}`, `src/pc/cd/xa.{h,c}` (r2: the resampler), `docs/pc-port.md` | on the play path (headless, `--audio-wav`) `xa_to_sink` > 0 at the door scene, `cd_dropped` 0, nonzero WAV samples over those vblanks; `pc_xaplay` unchanged | `pc_selftest` case (a synthetic XA sector reaches `cd_input` through the installed sink); farm play-path run | - | 1–1.5 | none |
| S16 | **snd-census2** (implemented: `m7-sndcensus2` r1, dispatched by the orchestrator under D9; figures in "S16 census figures" below) | every VAB/SEP pair on the disc through the native libsnd: open each bank, play each of the 125 sequences headless for its linear length plus one loop, count rejected opens, tones, VAGs and events | `src/pc/sndtest/sndtest.c` (a `--census` mode reading `extract/`), `tools/sound_census.py` (the join list) | 182 VAB opens and 75 SEP opens accepted, 125 sequences reach EOT, 113 CC99 loops rewind once; figures only, under `build/` | `pc_sndtest` synthetic cases for the new mode; the census run local | - | 1.5–2 | none |
| S17 | **snd-sdl2** (approved 2026-11-10; rewritten for the user's answer 2: the audio slows with the game, no drop) | the output's timing: the device resamples the ring by a ratio that follows the ring's fill level (dynamic rate control, smoothed and bounded), so a slow game gives slower, lower audio instead of gaps and a short hitch is absorbed by the prefill; the game's virtual time stays exact (735 frames a vblank) and nothing paces the game; below the lower bound (a long stall) a ramped silence; a prefill of a few vblanks, the latency target as an option; counters for underruns, drops, stalls, the ratio's minimum and maximum and the latency | `src/pc/sdl/audio.{h,c}` (the output stage only; `--audio-wav` and every headless comparison stay bit-identical), `docs/pc-port.md` | underruns, drops, ratio and latency printed. A 10-minute run (dummy SDL drivers) at full speed has 0 underruns and the ratio in a small stated band around 1.0; an injected slow stretch (every vblank 25 % late for 10 s) has 0 underruns and the ratio falls to match; an injected long stall is counted as a ramped stall | `pc_selftest` (`audio_sink_test.c`: the counters, the prefill, the controller's response to a step in game speed; deterministic, no device, no clock) | - | 1.5–2 | none |
| S18 | **snd-phase1** (approved 2026-11-10; implemented: `m7-sndphase1-r1`: the key write moves to the next tick's start, rule T [M]; 81 of 81 key ons on Redux's voice, 79 on its tick, 2 one tick early [?]; group 9 [M], a Redux ENVX deviation, native keeps psx-spx: `docs/sound-d9-alloc.md`, "Rule T", "Group 9") | the [A] first-event phase and group 9: apply R1's sequencer-tick frames and voice-5 ENVX/ENDX | `src/pc/psyq/libsnd_seq.c`, `tools/pc/libsnd_check.py`, `docs/sound-d9-alloc.md` | the scripted route's 81 score key ons on Redux's tick (±0 or a listed reason); group 9 settled [M] or left [?] with the observation | `pc_sndtest`, `make pc-libsnd` | R1 | 1–2 | R1 |
| S19 | **snd-fix2** (approved 2026-11-10; implemented: `m7-sndfix2-r1`, R2 recorded: all twelve items [M], the recording overturning seven of them (the square gain, the p/63 pan law, the table-quantised bend, no `SsUtKeyOnV` hold, the key-on serial, the 4-state `SpuGetKeyStatus`, `SpuSetKey` leaving libsnd's queue alone); `make pc-libsnd` unchanged; `docs/sound-d9-study.md`, "R2 fixture observations") | the S2 leftovers: apply R2's fixtures (the volume scales of `SsSetMVol`/`SsSetSerialVol`/`SsSetRVol`, `SpuGetKeyStatus` status 3, `SpuSetKey(2, m)`, the `SsSetMono` fold, the `func_80070694` gain law, the pan law, bend endpoints, default controllers, the `SsUtKeyOnV` hold, a key on/off pair in one tick, a 17-note overflow, tone priority) | `redux/libsnd_probe.lua` (fixture mode), `tools/pc/redux_libsnd.py`, `src/pc/psyq/{libsnd.c,libsnd_seq.c,libspu.c}`, `docs/pc-port.md` | each listed [A] becomes [M] or stays [A] with the fixture that could not tell; `make pc-libsnd` no worse | `pc_sndtest` cases per fixture | R2 | 2–3 | R2 |
| S20 | **Closed as an acknowledged deviation** (R-Q6, user, 2026-11-29). The archived emulator comparison reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands within ±3 dB per channel. The opening KON gap is 735 samples on native and 747 on Redux (12 samples, 0.27 ms). The fresh Redux capture reached 149/166, with two additional left-channel misses from changes in its dry and wet components. The cause of those changes is open. Shifting the second KON reached 164/166. The private r4subtick2 trial replaying all 15 KONs reached 165/165. The user’s S23 listening check is the 1.0 audio sign-off. Further S20 investigation is optional after 1.0. [S20 measurements](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1). Historical work: **snd-reverb2** (approved 2026-11-10; items 1–2 done `m7-sndreverb2-r1`: R1's register stores native and traced, the work area against R3 bit for bit on the newest steps after the IIR rounding [R]; item 3 measured by `m7-r4cmp2-r1`: R4a FAIL 122/167 RMS channel-windows, 21/21 bands each channel; review-corrected swaps (`m7-r4dry1-r1`): 35 wet-only, 9 both, 1 dry-only (234.3 R), no unexplained; 44/45 pass wet replacement, no native defect established; m7-r4wet1-r1: 234.3 R is relative key-on timing (−10..+32 samples between notes), measured per-note KON offsets put the dry sum within 0.1 dB (+0.078835); next Redux batch granularity vs native scheduling, S18 rule T; exact EON taps/native replay isolate current input from accumulated history; Redux-input substitution resolves 20 original failures but introduces 18, and 235.3–235.5 L plus four silent-input R tail failures remain; m7-reverbpar1-r1: impulse exact through 16384 frames; synthetic step DIFF IIR first differs at 10146 (-32768 / -32727), comb/APF1/APF2 stress controls fit extra intermediate saturation against psx-spx, no DSP edit without a user ruling; directly observed actual dynarec reference input is exact through 800000 frames from zero and captured live history, disproves the earlier reconstructed input; interpreter control differs in routing/input and exercises the APF1 saturation (not an acceptance replacement); actual-input swap resolves 44 original failures but adds five (diagnostic only); fresh fixed 228–238 s R4a FAIL 15/122 RMS, 20/21 bands per channel with jingle 5.3 s earlier, retimed diagnostic still FAIL 122/167 RMS and 21/21 bands; next investigate input routing/scheduling and dry timing; reverb unverified; component tables in `docs/sound-d9-reverb.md`, "R4a component attribution"; m7-r4ref1-r1: declared-start DSP-source replay (Redux's reverb.cc and the native reverb.c in scratch harnesses; impulse 0x4000, step 0x1000, noise ±8,000: in-range inputs, unlike reverbpar1's saturating step), every DSP stage equal; the native DSP replays Redux's whole capture bit for bit under Redux's key-on-latched EON send; the residual is the send (native reads EON live, psx-spx silent): 153/167 against a live-send reference; ruled 2026-11-27: the send follows Redux's key-on latch [R], no intermediate saturation; m7-r4latch1: send latched at each key on's sample (`voice.c`), the production latch replays Redux's whole capture exactly (881,871/881,871 masks and wet frames), the S20 diagnostic at that revision measured 15/122 (retimed 122/167; byte-identical to the live read in this route); next divergence: the jingle's opening notes, whose send in Redux depends on whether a sample boundary falls between the tick's KON and EON stores; reverb unverified; m7-r4kongap1 diagnostic: 38 phrase keys plus six menu keys, fixed 121-cycle KON→EON gap; phase ≥647/768 keeps old EON; scratch c first-KON window 144/166 RMS, bands 21/21 each, area −1.99 dB, still FAIL (a 114/166, −0.40 dB; see “R4a KON to EON store clocks”); m7-r4live1 continuous boot R4a FAIL 149/166 RMS and 21/21 bands per channel from first KON, 83/93 RMS and 21/21 bands per channel in the former fixed window; reverb unverified) | the reverb against Redux: register values, work area, wet audio (`docs/sound-d9-reverb.md`, "The Redux recording needed", items 1–3) | `src/pc/spu/reverb.c`, `src/pc/psyq/libsnd.c`, `docs/sound-d9-reverb.md` | diagnostic comparison over the ten seconds beginning at the first native jingle key-on (window ruled 2026-11-28; tolerances ruled 2026-11-10: RMS ±1 dB per 100 ms, ±3 dB per third octave, 100 Hz to 10 kHz) | `pc_sputest` vectors; `pc_sndtest` | R1, R3, R4 | 1.5–3 | R1, R3, R4 |
| S21 | **snd-bgm1** (approved 2026-11-10; implemented: `m7-sndbgm1-r1`, R5 recorded: the rewinds on Redux's tick (+0), 4,952 of 5,056 score key ons on Redux's voice (97.9 %), the stage change and the pause equal, the 79 other groups attributed (19 group 9's class, 60 rule B); no native defect; `docs/sound-d9-alloc.md`, "R5 and S21") | stage BGM over a long run: R5's capture through `libsnd_live.py` (score calls, key ons on Redux's voice, the loop rewind's tick, close/reopen on a stage change, the pause menu) | `tools/pc/libsnd_live.py`, `src/pc/psyq/libsnd_seq.c`, `docs/sound-d9-alloc.md` | the rewind on Redux's tick (±0); score key ons on Redux's voice at least the game-over figure (65 %), each class of mismatch attributed; the pause menu's calls equal | `make pc-libsnd` with R5 | S18, S19, R5 | 2–3 | R5 |
| S22 | **snd-xa2** (approved 2026-11-10; m7-sndxa4-r1: compensated level PASS 732/732 RMS, 42/42 bands at original tolerances; Redux CD read cadence accumulates about 59 ppm of packet-boundary silence, acknowledged reference deviation, native documented model/gains unchanged; one content anchor, no sink change; command-to-onset start PASS +9.804 samples native later vs marked interpreter Redux, 294-sample sector, drive path only; scene-to-command scheduling untested (±1 vblank), full scene-start acceptance unproved, original dynarec command timing unmeasured; `docs/sound-d9-xa.md`) | XA level and start against R4's audio (the door scene's XA start vblank, the CD volume and `CdMix` level) | `src/pc/cd/xa.c` (sink only), `docs/pc-port.md` | the XA start within one CD sector's time of Redux's; RMS within R4's tolerances | `pc_selftest` | S15, R4 | 0.5–1 | R4 |
| S23 | **snd-listen1** (approved 2026-11-10) | the user's listening list: menu SE, first stage BGM past its loop, door-scene XA, the game-over jingle with reverb; WAV commands in `docs/pc-port.md` | `docs/pc-port.md` | the user listens | - | S15, S17 | 0.5 | none |

**Original sequencing plan (2026-11-10). Can start with no new Redux recording:** S15, S16 and S17 (and S23's text). S18–S22 each wait on a recording below.

**Two lanes.** Lane A, the output side, takes S15, then S17, then S22. Lane B, the library side, takes S16, then S18, then S19,
then S21. S20 goes to whichever lane is free when R1, R3 and R4 are in. S23 closes. S15/S17 and S16/S18/S19 share no file except
`docs/pc-port.md`. S20 and S19 both touch `libsnd.c`, so they should not run at the same time.

**Estimate:** 11.5–18 lane-days for S15–S23 in all, on top of S1–S14. That is about 6–9 calendar days on two lanes, not counting
the wait for the recordings. Of that, S15–S17 (4–5.5 lane-days) need nothing from Redux.

### S16 census figures (`m7-sndcensus2` r1)

`make pc-sndcensus` (2026-11-09, lane3 on 5c7ba8ed5 + 55a4b4383; about 2 min) runs `tools/sound_census.py --join` into
`pc_sndtest --census`, which reads the archives under `extract/` and writes figures only to `build/pc/sndcensus/census.txt`. Each bank
is opened and streamed in 0x800-byte parts as the game streams it; each sequence plays alone on a fresh library (the game's
`SsSetTableSize(..., 4, 4)` and `SsSetReservedVoice(15)`, `SsSepPlay(acc, n, 1, 1)`, a sequencer tick and 735 SPU frames per hook)
for its linear length plus one loop: to EOT, or through the hook of the second rewind. The join list gives each item's expected
window from the format (the hook formula of the per-hook budget, the CC99/CC6 loop), and every item matched it: **PASS, 0
mismatches.**

| item | figure |
|---|---|
| join | 182 VAB and 75 SEP occurrences, 125 sequences. 65 SEPs pair with the same-stem bank of their archive, `common2.sep` (INIT_DAT) with `common2.vab` (SUPPORT.BIN), and the 9 `tori00_3.sep` with their archive's slot-3 bank ([A]: a reading of the `_3` suffix; the game's bank comes from its sound command; each score has one note on, and all 9 find a tone in that bank) |
| VAB opens | **182 of 182 accepted**, 0 rejected; each streamed in exactly ceil(body / 0x800) parts; SPU RAM equal to the body in 182 of 182; 2,109 of 2,109 VAG addresses resolved |
| tones | 5,276 of 5,282 tone records resolved. The 6 others are `e_lb00b.vab` (ST1A_01, ST1A_02) program 0 tones 7–9, whose key range is empty (low 1, high 0): the library refuses them ([A] bounds rule) and no note can select them, so play is unchanged |
| SEP opens | **75 of 75 accepted** with every physical sequence, and 75 of 75 at the game's own count (the 7 SEPs that open 1 of 2) |
| sequences | 125 played: **13 to EOT** (the 12 without a loop and `m_tw01b.sep` sequence 1), **112 loops rewound** at the predicted hook and replayed their body to the second rewind at the predicted hook; 298,225 events, 147,064 note ons, 156,086 matching tones = 156,086 key ons (no layer dropped for want of a voice); 553,180 hooks (2 h 34 min of sound), the longest window 28,207 hooks |
| untoned notes | 9, all in `m_tw01b.sep` sequence 1: channel 5 keys 37 on drum program 1, which has tones for 36 and 38 but none for 37 (silent under the format's key-range rule) |

**Where the row's acceptance differs, and why.** The row expected 125 sequences at EOT and 113 loops rewinding once. (1) All 113
CC99 loops on the disc have the count CC6 127 (infinite), so a looping sequence never reaches EOT in play; all 125 reach EOT in the
open's linear walk (the open validates every stream to its EOT: the 75 accepted opens). (2) `m_tw01b.sep` (ST05_01) sequence 1 opens
its loop with CC99 20 on channel 2 but sets the count (CC6 127) and closes it (CC99 30) on channel 0. With NRPN per channel (MIDI's
rule, and the native sequencer's) the count never arms, so the sequence plays to EOT at hook 3,087 (51.5 s) without looping: 112
loops, not 113. [A] whether the original library keeps the NRPN per channel or per track is not recorded; a capture of that music
past 51.5 s decides it (R5 could include it). No library defect was found, so none was fixed.

### Redux recordings wanted (for one approval)

All runs are local, on the user's disc and BIOS (SCPH-7001). The outputs go under `build/` and never into git. The time per pass is
about 50 ms (`docs/emulator.md`, the route replay figures). The SPU Write breakpoint's extra cost is not measured, so the times
below are rough bounds.

| # | recording | route | what it settles | rough run time |
|---|---|---|---|---|
| R1 | (recorded: `m7-sndphase1-r1`, 4 min 48 s, figures in `docs/sound-d9-alloc.md` "Rule T" and `docs/sound-d9-reverb.md` "Redux recordings R1 and R3"; ENVX/ENDX read over frames 14,880–15,340, all voices) the game-over route (`docs/pc-port.md`, "Game-over jingle", `$P`) with the probe extended by three lines: a value-change line for the reverb registers (`1F801D84/86`, `D98/9A`, `DA2`, `DAA` bit 7, `DC0..DFE`), one line per library sequencer tick with its frame, and ENVX/ENDX reads of voices 5 and 7 over ticks 15,030–15,040 | `redux_libsnd.py $P --until-pass 7600` | reverb type-to-preset, which call programs vLOUT/vROUT and at what scale, EON per voice (S20); the first-event phase (S18); group 9 (S18) | 10–20 min |
| R2 | (recorded: `m7-sndfix2-r1`, 2 runs of 91 s, 193 s in all, both agree; 21 fixtures with synthetic SEQs on the menu's VAB, its public header fields poked and restored (no free bank slot for a synthetic VAB); `docs/sound-d9-study.md`, "R2 fixture observations") the S2 fixture batch (synthetic public-format VAB/SEP, probe-only poke): about 12 fixtures, one per S19 item | fixture mode | the S19 [A] items | 3–5 min each, about 1 h |
| R3 | (recorded with R1: `--snaps`, `--snap-ram 0x7e0c0-0x80000`, 54 snapshots; `docs/sound-d9-reverb.md`) SPU RAM from save states at 3–4 vblanks inside the jingle (the reverb work area `7E0C0h..7FFFEh`), as the bank study did | the R1 route | the reverb core (S20) | 15–20 min |
| R4 | **R4a jingle** (S20) is recorded continuously from boot through the phrase with the CPU-clocked Redux tap and patch 0007 enabled (R-Q4). The former frame-14,580 state playback is diagnostic. The two other references begin from prepared states: **R4b door XA** (S22, frame 9,850, `r4b-door-xa.wav`); **R4c first-stage BGM** (S23, frame 10,350, `r4c-bgm.wav`); exact preparation and recorder/playback commands in `docs/sound-d9-reverb.md` | `$P` boot route for R4a and prepared states for R4b/R4c; patched Redux, SCPH-7001; no playback input for R4b/R4c; R4c leaves the player standing | R4a: reverb pass criterion (S20); R4b: XA level and start, to be compared by S22; R4c: stage-BGM reference, to be compared by S23 | R4a boot route; R4b 50 s and R4c 90 s real time, plus recorder/window setup |
| R5 | (recorded 2026-11-10, `config/pc_r5_bgm.press`; `docs/sound-d9-alloc.md`, "R5 and S21") a long stage-music capture with keys: the menu with cursor moves, confirm and cancel; the first stage live for at least 3 min (two loop rewinds of `m_op01b.sep` sequence 0 at 74.0 s, then every 51.2 s), the pause menu opened and closed once, then a stage change (bank reload, `func_8001B33C`) | a new `--press` script | S21's loop, the pause and the reopen; more menu SE for (a) | 20–30 min |

Order: R1 first (cheap, settles three tasks), then R2, R3, R4, R5. R3 and R4a serve the reverb; R4b serves XA, R4c stage-BGM listening, and R5
only for S21.

### Questions for the user (answered 2026-11-10)

1. **Approve S15–S23 and the recordings R1–R5** (all, some, or none yet)? S15–S17 need no recording.
   **Answer: S15–S23 and R1–R5 are approved.**
2. **Audio pacing (S17).** When the game runs slower than real time, should the audio device stay a drain (today: silence when it
   runs dry, the game is never paced by audio), or should the window pace the game from the audio queue? The recommendation is to
   keep the drain and add counters and a prefill, because the plan's rule "the device never paces the game" keeps virtual time
   exact.
   **Answer: neither option as written. "Audio should slow down if the game slows down. The player shouldn't have the audio drop
   if the game slows."** The game's virtual time stays exact (735 frames a vblank into the sink, as before) and the audio does not
   pace the game; the output stage plays what the game produced at the speed the game produced it (dynamic rate control). S17's
   row above is rewritten for it; the design is in `docs/pc-port/clock-and-pad.md`, "Output timing (D9 S17)".
3. **The reverb tolerances** in `docs/sound-d9-reverb.md` (RMS ±1 dB per 100 ms, ±3 dB per third octave from 100 Hz to 10 kHz) are
   proposed, not ruled. Are they the pass line for S20?
   **Answer: accepted.** RMS ±1 dB per 100 ms and ±3 dB per third octave from 100 Hz to 10 kHz are S20's pass line
   (`docs/sound-d9-reverb.md`).


## Probe format (S1)

The log header is `libsnd 2`. The parser also accepts `libsnd 1`, which has no frames, voices or keys. Each `call` line
carries `frame=N`, the probe's GPU::Vsync count. A passive Write breakpoint over the SPU registers (0x1F801C00, 0x200
bytes) decodes the store (sb/sh/sw) at the faulting pc and keeps a shadow of the 24 voices and of the KON/KOFF words.
It writes:
- `key FRAME on|off MASK in=SEQ|- pc=PC`, once per key-on/off store from game-side code (`in=` names the open library call, by its `seq`, or `-`);
- `voice FRAME V vl=.. vr=.. pitch=.. addr=.. adsr1=.. adsr2=.. repeat=..` for each voice keyed on. A register that was
  never written prints `?`.
- one `spu REG COUNT` summary per written register at the end.

Python derives the EOS changes from the `SsIsEos` call/return pairs (per access number and sequence) and needs no new
probe line. The JSON schema is 2: `calls[].frame`, `keys[]`, `voices[]`, `eos[]` and `spu_writes{}`. The probe only
reads registers and never writes them.

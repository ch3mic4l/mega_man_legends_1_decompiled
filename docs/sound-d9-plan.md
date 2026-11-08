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
- `make check` (the PS1 side is untouched), `make pc-check`, and the farm suites `make pc-test-farm` /
  `make pc-san-test-farm` on the final tree of every task that touches code.

## Module layout

```
src/pc/spu/        the shared software SPU (no libsnd/libspu knowledge)
  spu.h            the narrow voice interface (below); the only header the libraries include
  spu_ram.c        512 KiB sample RAM, transfer writes with the observed rounded DMA span
  adpcm.c          SPU ADPCM: 16-byte blocks, 28 samples, filters 0-4, loop start/repeat/end flags
  voice.c          24 voices: pitch counter, 4-point interpolation (psx-spx), key on/off, ENDX
  adsr.c           the envelope: attack/decay/sustain/release, linear/exponential, ENVX
  mix.c            voice volume (fixed and sweep), main volume, clamping, 44,100 Hz s16 stereo
  reverb.c         S1-S12: a stub that records the mode/depth/flags and adds nothing ("no reverb")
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
  not replace `VSyncCallback(func_800123FC)`. The voices render even when game callbacks are suppressed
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
| S5 | **spu-mix1**: voice and main volume (fixed, sweep), clamping, the reverb stub, `pc_spu_render` | `src/pc/spu/{mix.c,reverb.c}` | an exact stereo render of a two-voice vector; the reverb mode is stored and has no effect. **Wired** (`snds5adapt1`): `pc_game`'s sink renders it, feeds the CD queue and ticks the sequencer (`docs/pc-port.md`, "Sound output (D9 S7)"); the game volumes and the CD volume since `libspu1` (S8); waits: reverb (S14) | `pc_sputest`; `pc_selftest` (`audio_sink_test.c`) | S3 (∥ S4) |
| S6 | **snd-clock1**: the sound tick in `clock.c`, the 49/10 accumulator, the post-callback sequencer hook, XA into `pc_spu_cd_input` | `src/pc/runtime/clock.c`, `src/pc/cd/xa.c` (sink only) | 1 virtual hour = 158,760,000 frames exactly; the hook order is checked | `pc_selftest` cases | S5 (an interface stub is enough) |
| S7 | **snd-sdl1**: the SDL3 stream, `--no-audio`, `--audio-wav` | `src/pc/sdl/audio.c`, `src/pc/game/pc_main.c` | the headless WAV length equals virtual time × 44,100; no device when headless. Its sink is the S5 adapter since `snds5adapt1` (audible since `libspu1` (S8) sets the main and CD volumes) | `pc_selftest` (WAV header/length; `audio_sink_test.c`) | S6 |
| S8 | **libspu1**: raw voice attributes, `SpuSetKey`, `SpuGetKeyStatus` from S2's table, transfers, reservation, reverb setters (stored), all through `spu.h` | `src/pc/psyq/libspu.c` | the direct-SE replay matches S1's `key`/`voice` lines (masks, sample addresses, pitch, ADSR) | `pc_sndtest` direct-voice cases. **Done (`libspu1`)**: attributes by field mask, `SpuSetKey`, the key shadow (`SpuGetKeyStatus` 0/1), `SsSetMVol`, `SsSetSerialVol` (new `pc_spu_cd_volume`), reverb setters stored; waits: S2 (status 3, the field-bit and volume-scale fixtures), S11 (mono fold, sharing voices with the sequencer), S14 (the reverb effect), S12 (replayed statuses: 85 acknowledged) | S3, S4, S2 (status) |
| S9 | **libsnd-vab1**: VAB head/body parse with bounds checks, sample bases, the -2/id contract, the rounded copy span, `SsUtGetVagAddr`, close/reopen | `src/pc/psyq/libsnd.c` | the 92 recorded `SsUtGetVagAddr` results and 634 part counts reproduce; synthetic VAB edge cases (first/last/invalid sample) | `pc_sndtest` with a synthetic VAB | S3 |
| S10 | **libsnd-seq1**: SEP/SEQ parse, open/play/close (`SsSeqStop` is not linked in the EXE; pause/resume is **unresolved**: S2's `b_pause` called `SsSeqPlay` mode 0 at t=8 as an experiment, and voice 0 still keyed on at t=16, before the mode-1 call at t=38, so mode 0 is not shown to pause, nor mode 1 to resume or restart; S10 implements no mapping until a fixture tells them apart), access numbers, tempo accumulator, running status, notes → tone by key range → `spu.h` voices, controllers 7/10, program change, bend, end of track, repeats, `SsIsEos` | `src/pc/psyq/libsnd.c` (`libsnd_seq.c` if it grows past ~600 lines) | synthetic SEQ/SEP event vectors and S2's fixture table; `m_gover.sep` seq 0 runs 89 events and ends near 7.31 s (local, not in git) | `pc_sndtest` synthetic SEP/SEQ | S9, S2 |
| S11 | **libsnd-alloc1**: voice allocation inside the 0x7fff reservation, priority and stealing, release tails, queued `SsUtKeyOffV`/`SsUtKeyOnV` | `src/pc/psyq/libsnd.c` | allocation matches S1's `key` lines on the scripted SE path and the game-over capture | `pc_sndtest` allocation cases. **Implemented (`libsndalloc1`); game-over replay compared (`snd-gameover1`, below); acceptance pending: the live game differs in 6 of 15 jingle key-on groups (`sndgover1-r2`), and the [A] fixtures are still open**: the [M] figures here are a consistency check on the recording, not a replay of this allocator's choices. Implemented: allocation only below the reservation, the lowest free voice first [M: the scripted SE capture's 81 key ons below voice 15, none on a keyed voice, none past a never-used one]; a releasing voice stays owned until its envelope reaches 0 [P]; the voices `SsUtKeyOnV` holds and every queued key on/off are never taken; when full: the releasing voice with the lowest envelope (then the older key off), else steal the active voice of lowest tone priority not above the new note's (then the oldest), else drop; layered tones each take a voice; `SsUtKeyOnV`/`SsUtKeyOffV` queued to the next tick, the later request of a voice cancels the earlier; `SsUtKeyOffV` of a sequence's voice ends that sequence's ownership. S12's replay (`sndreplay2`) ran it on the scripted SE path: all 88 SE key ons on the recorded voice and address; of the 81 score key ons, 46 on the recorded voice, the rest after a cascade from tick 15037, where the recording takes voice 6 and the allocator voice 5, which its [P] end-mute rule had freed early (a one-shot that reached its end): attributed to that rule and the one-hook phase of S10's zero-delta [A] (open: `docs/pc-port.md`, r1 P1-3; its 161 tick differences acknowledged by count and digest), not to the lowest-free rule, which is kept. The game-over capture (`snd-gameover1`, two Redux runs equal): SE key ons 384/384 on the recorded voice and address; score key ons 1273 recorded / 1273 native, all paired, 551 on the recorded voice, native one tick earlier (1271) or two (2); the jingle's window (ticks 13379-13655: 38 key ons, 24 on the recorded voice, 9 of 15 groups equal) has 6 differing groups, attributed in `docs/pc-port.md` ("Game-over jingle (D9 S13)"): 3 key ons where the recording re-keys a sounding voice keyed 1-2 ticks earlier, each re-key with another sample or pitch, which none of the four rules does (rule A, unresolved [?]), and the rest a cascade from that ownership; the lowest-free rule never contradicted, so all four rules stay. The live game-over run (`sndgover1-r2`: `pc_game --trace-sound` against the capture, `tools/pc/libsnd_live.py`): 38 key ons on each side, all paired, 26 on the recorded voice, each one frame earlier (the stamp); 6 of 15 groups choose other voices (A ×2 at +131 and +286, B ×4), and the live choices differ from the replay's at +181, +183 and +286, since each run's release state is its own. Waits: the live comparison's A, B, P, R and K items (`docs/pc-port.md`, "Game-over jingle (D9 S13)"); an ENVX/ENDX observation of voice 5 around ticks 15036-15037 to settle the end-mute attribution;  S2 fixtures for the [A] choices (the full-reservation order, the priority gate and its tie order, the hold of an `SsUtKeyOnV` voice, a key on/off pair in one tick, the mono fold of `SsSetMono`); a fixture for rule A: re-key sounding voices 1-2 ticks later with another sample or pitch, record the voices taken | S8, S10 |
| S12 | **snd-replay2**: `pc_sndtest --replay` with local bank/SEP bytes from `extract/`; compares key events, voice attributes and the EOS frame; lists the S11 allocator's voice choices against the captured key ons (scripted SE path and game-over), each mismatch attributed to an allocation rule, which closes S11's acceptance; `make pc-libsnd` becomes the real-sound acceptance | `src/pc/sndtest/sndtest.c`, `tools/pc/libsnd_check.py` | the game-over replay: same call order, same keyed voices/sample addresses, EOS at the recorded vsync (±0, or a listed reason) | `make pc-libsnd`. **Implemented (`sndreplay2`); game-over replay run (`snd-gameover1`)**: `pc_sndtest --replay IN OUT --bank DIR --trace FILE` (`load`, `tick`, `eos` lines; synthetic cases in `pc_sndtest`), `libsnd_check.py`'s bank replay, which judges (tick masks, SE voice, start address and pitch register (`attr ... START WANTPITCH`), key-event start address and pitch, the EOS transition at the recorded tick; unlisted differences fail, `bank:` entries in the yaml with an exact count, a digest of the value-bearing identities (position plus both sides' masks or values) and reason, `--bank-diagnostic`); on the scripted recording: SE key ons 88/88, score key ons 81 recorded / 81 native, 46 on the same voice, native one hook earlier (79) or two (2), contradicting S10's zero-delta [A] (open, blocked on a frame-numbered capture: the game-over capture did not settle it; 161 tick differences acknowledged); the plain smoke's 2 differing ticks are the library's key offs (0xFF0000, 0xFFFFFF) with no score playing, which native does not write (acknowledged, cause unknown, not the [A] phase); neither of those recordings reaches an EOS. The game-over capture (local, not in git; `snd-gameover1`): 25481 calls and 13951 ticks replayed, 0 unexpected bank differences; `m_gover.sep` (1 record) and `m_op01b.sep` (2) both load at 0x8013B000 in bank 4, so KNOWN_SCORES is keyed by address, bank and record count; the jingle's natural end is polled in ticks (13807, 13809] and native ends at 13808 (±0); the stage music's end is one tick late (13286 against (13281, 13285]), the same open first-event phase; the plain (no-tick) replay's 73 `SsIsEos` differences (frames 15329-15471) are that replay having no sequencer ticks | S11, S7 |
| S13 | **snd-gameover1**: the milestone in `pc_game`: the jingle plays and the wait ends without Start; a WAV labeled "no reverb"; the user's listening check | `src/pc/game/`, `docs/pc-port.md` | the play path reaches game over and leaves it with no Start press, at the Redux EOS frame; the user listens | the play-path farm run. **Pending (`snd-gameover1`, `sndgover1-r2`)**. Met: the jingle starts at the playback transition (`SsSepOpen` and `SsSepPlay` at the end of step 2, vblank 13,679), the EOS (step 4 → 5) comes 440 vblanks later, against the Redux EOS 440 frames after its `SsSepOpen` (±0; the step-4 wait itself is 402); no Start; a farm play-path run with no missing function leaves GAME OVER. Not met: the live call and key comparison (`pc_game --trace-sound`, `tools/pc/libsnd_live.py`): the score calls and their order equal, 38/38 key ons, but 6 of 15 key-on groups take other voices (A ×2: the capture re-keys a sounding voice, unmodelled; B ×4: the cascade), the 0x6A180 pitch (P: Redux 0x8B1, live 0x843), a one-step pitch on 6 key ons (R: 0x16A0 against 0x16A1), the capture's key off of voices 0-14 at the start (K) and the bank-transfer pacing (L); the listening check is the user's; figures and the WAV command in `docs/pc-port.md`, "Game-over jingle (D9 S13)" | S12 |
| S14 | **snd-reverb1** (after the first slice): the reverb workspace and delay lines (psx-spx), then a wet comparison | `src/pc/spu/reverb.c` | the label "no reverb" is dropped only with a measured comparison | `pc_sputest` vectors | S13 |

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

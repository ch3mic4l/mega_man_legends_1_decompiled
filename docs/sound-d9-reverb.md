# D9 S14: the SPU reverb

The reverb unit in `src/pc/spu/reverb.c`, written from psx-spx (`SPU Reverb Registers`, `SPU Reverb Formula`, `Reverb Buffer
Resampling`, `Reverb Computation Order`, `SPU Reverb Examples`). No other implementation was read. Tags: **[P]** psx-spx
states it, **[R]** measured in PCSX-Redux as a black box, **[A]** an assumption psx-spx leaves open. Recording R1 (D9 S18,
`m7-sndphase1-r1`) measured the register values the game's library writes and when (below, "Redux recordings R1 and R3"); the core's
work area was compared with recording R3 in S20 (`m7-sndreverb2-r1`, "Work area: native against R3"); mixed audio was measured by the R4 tap below. R-Q6 (user, 2026-11-29) closes S20 as an acknowledged deviation against Redux
(see [Status](#status-acknowledged-deviation-against-redux)). Where R1 contradicts a row, the row says so and the recording wins; S20 made the code follow it.

## Rules

| Rule | Tag |
|---|---|
| The work area is sound RAM: `mBASE..7FFFEh`, the same RAM the voices read; mBASE = (80000h - size) / 8 in 8-byte units | [P] |
| Writing mBASE sets the current buffer address; after every right-side step `BufferAddress = MAX(mBASE, (BufferAddress+2) AND 7FFFEh)` | [P] |
| Every address is relative to the buffer address and wraps within `mBASE..7FFFEh`; src/dst/disp registers count 8 bytes | [P] |
| The formula: SAME, DIFF (the other side's `d` register), COMB1..4, APF1, APF2, output | [P] |
| Memory accesses in the "Reverb Computation Order" list, so aliased offsets see the same values as listed | [P] |
| Volume products divided by 8000h; values written to memory saturate to 16 bits | [P] |
| Division as an arithmetic shift right by 15 (floor), as in the mixer | [A]; the APF and COMB stages [R] bit for bit on R3 |
| The IIR's rounding: `(in + [d]*vWALL)*vIIR` and `[m-2]*(8000h - vIIR)` floored apart (psx-spx gives the formula `(in + [d]*vWALL - [m-2])*vIIR + [m-2]`, no rounding) | [R] (S20, R3: 324/324 SAME/DIFF pairs; one floor over the difference 209/324) |
| Intermediate sums (the reflection sum before the IIR, the COMB sum, the APF prewrite and post-add values) are not saturated; the output after the output volume is | [A], **ruled** (user 2026-11-27: no intermediate saturation; native keeps psx-spx's memory-only saturation though Redux clips some; they part only on overflow, m7-r4ref1, m7-reverbpar1) |
| Left on one 44,100 Hz cycle, right on the next | [P] |
| The pairing starts on left at reset | [A] |
| Input and output resampled with the 39-tap FIR's coefficients | [P] |
| Input: the FIR sum `>> 15`, clamped, taken on the channel's own cycle. Output: the new sample on its cycle and 0 on the other through the same FIR, `>> 14` (gain 2, as a zero-stuffed stream loses half its level), clamped | [A] |
| The output volume (`vLOUT`/`vROUT`) applies before the output FIR, the formula's order | [A] |
| SPUCNT bit 7 clear: nothing is written, every read and the output continue | [P] |
| The preset registers and sizes | [P] (table in `reverb.c`) |
| Reverb type numbers: 1 Room, 2 Studio Small, 3 Studio Medium, 4 Studio Large, 5 Hall, 6 Space Echo, 7 Chaos Echo, 8 Delay, 9 Half Echo | [R] type 2 = Studio Small (all 32 preset values and mBASE 0xFC18 as `reverb.c`); the others [A] the library's public mode order |
| Type 0: 32 zero presets and mBASE 0xFFFE, the unit running on a 16-byte area at 7FFF0h (psx-spx's "Reverb off" example; with zero volumes it writes zeros there). An unknown type: nothing written | [R] for type 0 (native since S20); unknown types [A] |
| Changing the type does not clear the work area (psx-spx asks the program to zero-fill it) | [P] |
| The input is the sum of the sending voices after their voice volume, clamped to 16 bits, from this frame | [A] |
| A voice sends while its EON bit and SPUCNT bit 7 were both set at its last key on's sample (the voice's first rendered frame after `pc_spu_key_on`, so the same tick's EON store counts), held until its next key on; a later EON store or a key off does not change it ("The reverb send: key-on latch") | [R] (user ruling 2026-11-27; m7-r4ref1: Redux's whole R4a capture replays exactly under it; psx-spx's EON gives the routing only) |
| The wet output joins the voice and CD sum before the main volume | [A] |
| A voice's EON bit follows the keyed tone's mode byte (VAB tone +1, psx-spx: 0 normal, 4 reverb), written by the sequencer tick's key write right after its key on (`SpuSetKey(1, …)` then `SpuSetReverbVoice`), in the tick after the note was dispatched | [P] the byte, [R] the moment (R1; native since S18, `libsnd_seq.c` `seq_key_flush`) |
| `SsUtReverbOn` sets SPUCNT bit 7 (the master enable) | [R] |
| `SsSetRVol` and `SsUtSetReverbDepth` **both** write `vLOUT`/`vROUT`, each `v * 7FFFh / 7Fh` (0x40 → 0x4080) (R1 contradicted the old [A] "Depth is recorded only"). `SsUtSetReverbType`, store by store: SPUCNT bit 7 cleared (only when set), `vLOUT`/`vROUT` 0, the 32 presets, mBASE, bit 7 set again (only when it was). Native since S20, every store through the unit's register file; `pc_sndtest` compares the trace with R1 | [R] |
| CD audio does not feed the unit: the game only calls `SsSetSerialAttr(0, 0, 1)` (CD mix on), never a CD reverb attribute | [A] |

Not modelled: the `vIIR = -8000h` quirk (no preset has it), reverb IRQs, the external-audio reverb input.

## What the game sets

From the Redux capture (`build/pc/libsnd-gover.json`, the S1 probe; local only):

```
SsUtSetReverbType(0)            boot, returns 0
SsUtReverbOn()                  boot
SsUtSetReverbType(2)            the first stage's start, returns 2
SsUtReverbOn()
SsUtSetReverbDepth(0x40, 0x40)
SsSetRVol(0x40, 0x40)
```

No other type reaches the capture, so the game-over jingle plays under type 2 (Studio Small, work area 7E0C0h..7FFFEh). The
highest voice start address in the capture is 77230h, below the work area. All nine active tones of the jingle's bank have
mode 4 (`docs/sound-d9-study.md`), so they feed the unit. That capture counted the writes per register (the 32 preset registers
2 each, `vLOUT`/`vROUT` 6, mBASE 3) but held no values and no audio; R1 has the values (next section).

## Tests

`pc_sputest`: per preset case, the first 24 non-silent frames and a digest of 16,384 stereo frames against
`tools/pc/spu_reverb_ref.py` (6 cases: types 1, 2, 5, 9, impulses and full-scale noise, which also wraps the Studio Small
buffer); silence in = silence out on every type with a zero work area; reverb off (type 0, output volume 0, no EON voice,
master off) bit-identical to the dry render; the master bit stops all writes while the output continues; writes stay inside
the work area; the same type written again does not restart the address; through `pc_spu_render`, EON voices change the
mix only after the delay. `pc_sndtest`: the tone mode byte drives EON, `SsUtReverbOn` only the master enable.

The Python reference is a second reading of the same text by the same author, so it catches slips, not a shared misreading
of psx-spx. Three hand mutants of `reverb.c` (the DIFF cross read, the output FIR gain, the APF1 write value) each fail
`pc_sputest`.

## Redux recordings R1 and R3

**Commands** (local, headless, one run; the `$P` presses of `docs/pc-port.md`, "Game-over jingle"; figures only, the logs, JSON, save
states and RAM copies stay under `build/`):

```
.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 --out build/pc/libsnd-reverb \
    --reads 14880-15340 --snaps 14950,15010-15060,15100,15200 --snap-ram 0x7e0c0-0x80000
.venv/bin/python tools/pc/redux_libsnd.py --out build/pc/libsnd-r1smoke      # the plain boot smoke, every store logged
```

The first ran 4 min 48 s (59,903 calls, 11 VAB opens, 15,350 ticks, 434 `reg` lines, 6,915 ENVX loads, 54 snapshots, each with its
RAM span), its calls, keys and voices identical to the old game-over capture over that capture's whole span (through frame 15,471):
the breakpoints and save states did not perturb the run. It logged the reverb registers on a value change; the smoke (5,576 calls, 143
`reg` lines) logs every store to `vLOUT`/`vROUT`, mBASE and the presets, the same value included, which is how a repeat is seen.

**Register values, by call** (main-gp stores; the BIOS's own writes in frames 31..715 end with mBASE 0xFFFE, SPUCNT 0xC001). Frames of
the route run; the smoke has the same calls at 1,521, 1,523, 2,353 and 2,413:

| frame | call | stores |
|---|---|---|
| 1,521 | `SsInit` | `vLOUT`/`vROUT` 0 (twice), mBASE 0xFFFE |
| 1,523 | `SsUtSetReverbType(0)` | `vLOUT`/`vROUT` 0, the 32 presets 0, mBASE 0xFFFE (bit 7 clear: SPUCNT not written) |
| 1,523 | `SsUtReverbOn` | SPUCNT 0xC001 → 0xC081 (bit 7 set) |
| 9,761 | `SsUtSetReverbType(2)` (the first stage) | SPUCNT bit 7 cleared; `vLOUT`/`vROUT` 0; the 32 presets = psx-spx Studio Small (dAPF1 0x33, dAPF2 0x25, vIIR 0x70F0, vCOMB1..4 0x4FA8 0xBCE0 0x4410 0xC0F0, vWALL 0x9C00, vAPF1/2 0x5280 0x4EC0, mLSAME..mRAPF2 0x3E4 .. 0x26, vLIN/vRIN 0x8000: equal to `reverb.c`); mBASE 0xFC18 (= (80000h − 1F40h) / 8); SPUCNT bit 7 set again (the smoke's store order; S20 corrected this row, which had the volumes after the presets) |
| 9,821 | `SsUtSetReverbDepth(0x40, 0x40)` | `vLOUT`/`vROUT` 0 → 0x4080 (= 0x40 · 7FFFh / 7Fh, 16,512) |
| 9,821 | `SsSetRVol(0x40, 0x40)` | `vLOUT`/`vROUT` 0x4080 again (the smoke's same-value stores) |

No other call writes them through the jingle; `vLOUT`/`vROUT` stay 0x4080 and mBASE 0xFC18 (snapshots).

**EON per voice.** EON_lo is written by the sequencer tick's key write (pc 0x80072CDC in the library's voice code), in the same tick and
right after its `SpuSetKey(1, …)`; the stage music sets and clears bits as its tones' mode bytes say. EON_hi (voices 16..23, the
game's direct sound effects) is never set by the game. Through the jingle (play at 14,889): 0x6B87 at its first key on (14,899),
0x6B9F (14,900), 0x6BBF (14,905), 0x6BFF (14,910), 0x6FFF (14,969), 0x7FFF from 15,019: every jingle tone has mode 4, so each voice it
keys gets its bit, and bits of voices it has not yet keyed keep the stage music's values (snapshots: 0x6BFF at 14,950, 0x6FFF at
15,019, 0x7FFF from 15,020).

**Work area (R3),** 7E0C0h..7FFFFh (4,000 halfwords) from the save states; sha256 prefix, non-zero halfwords, peak and RMS (as
signed 16-bit):

| frame | sha256 | non-zero | peak | RMS |
|---|---|---|---|---|
| 14,950 | e4e976b1754ea35b | 3,999 | 30,059 | 6,534.9 |
| 15,020 | e275291ac56a4f4e | 4,000 | 21,740 | 6,272.6 |
| 15,100 | fbc3df694ddb01e3 | 4,000 | 22,715 | 6,315.9 |
| 15,200 | ea0290ec32259674 | 4,000 | 21,098 | 5,906.8 |

From one vblank to the next nearly every halfword changes (15,011: 3,999; 15,012: 4,000): the unit writes at several offsets per
step, and its address advances about 735 bytes a vblank (a full turn of the 1F40h bytes in about 10.9 vblanks). The buffer address register is not in Redux's save state, so the rotation between snapshots is
not known: a cross-correlation of consecutive snapshots finds no stable shift (best shifts 842..1,183 halfwords, r 0.63..0.84, the
runner-up within 0.005; expected about 368 halfwords, 735.8 bytes, a vblank). S20 locates each snapshot from its own cells instead
(next section).

## Work area: native against R3 (S20)

**Command** (`docs/commands.md`): `pc_game` writes the native area at the same jingle's vblanks, then the tool compares (figures only):

```
.venv/bin/python tools/pc/game_run.py --frames 7600 --timeout 1500 $P --trace-state -- \
    --audio-wav build/pc/s20-reverb.wav --spu-snaps 13650-14000 build/pc/reverb-native
.venv/bin/python tools/pc/reverb_area.py          # build/pc/libsnd-reverb (R3) against build/pc/reverb-native
```

**The comparison.** Which cells: the newest 3 steps of the buffer (the APF1/APF2 writes of both sides, 12 cells, and the SAME/DIFF
pair of each side). Tolerance: exact (bit for bit) for those cells; the area's power over all pairs within 1 dB. Alignment: none by
clock. Redux's buffer address moves 1,237/1,238 or 832/833 halfwords (mod the area) between consecutive snapshot vblanks, once 2,453,
where a unit locked to the vblank moves 367/368 (native: always 367 or 368): Redux's SPU time at a save state is not its vblank's.
So each snapshot is located on its own. The all-pass writes of a step depend on work-area reads only (the COMB taps and the APF
sources), not on the input, so the step's 4 APF cells are recomputed at each of the 4,000 positions; only the newest steps match,
because every APF source cell is overwritten 4 steps later (mLAPF1 − dAPF1 is 516 halfwords from the step, the mRAPF1 write 512).
The end of the one run of matching positions is the newest step; a next position with only its left side matching is a snapshot
taken between the left and the right half. The SAME and DIFF writes of one side share the step's input, so an input that gives
both written values must exist; that tests the IIR without knowing the input (the voices' sum).

**Figures** (R3: 54 snapshots, frames 14,950..15,200; native: 351, vblanks 13,650..14,000, the jingle's first key on at 13,679
against Redux's 14,889, offset 1,210):

| | R3 | native |
|---|---|---|
| located (one run of matching positions) | 54/54 (runs of 3 or 4; 27 between L and R) | 311/351; the 40 others are vblanks 13,650..13,689, a quiet area (up to 10 vblanks into the jingle) where small values fit at several positions, the recorded position among them in 40/40 |
| APF cells of the newest 3 steps, exact | 648/648 | 3,732/3,732 |
| SAME/DIFF pairs with one input, under the [R] rounding | 324/324 | 1,866/1,866 |
| the same, under the old single floor (`(in + [d]*vWALL - [m-2])*vIIR` floored, `+ [m-2]`) | 209/324 | |
| the same, reading the own side's dDIFF (a mutant) | 0/324 | 12/1,866 |
| located position and L/R phase = `pc_game`'s recorded address and frame parity | | 311/311 |
| area RMS, native − R3 at the same game moment, 54 pairs | over all pairs −0.40 dB (within ±1 dB); per pair −3.58..+4.55 dB, 42/54 within ±3 dB (not judged: a snapshot's SPU time is not its vblank's) | |

**Deviations and their causes.** One: psx-spx gives the IIR as `(in + [d]*vWALL - [m-2])*vIIR + [m-2]`, one product, while Redux's
writes fit only the two products floored apart. psx-spx is silent on intermediate rounding, so this is no contradiction: the hybrid
rule copies Redux, tag [R] (`reverb.c` `iir`, the Python reference the same, the vectors regenerated). The APF and COMB stages, the
DIFF cross read and the address step needed no change. Not compared: the cells older than 3 steps (the input's history, which the
voices decide: the jingle's notes are not cell-for-cell the same moment in the two runs) and the wet output (R4).

## Wet audio: what R4's comparison runs

R4 is three separate user recordings (`docs/sound-d9-plan.md`, R4 row): **R4a jingle (S20, state 14,580)**,
**R4b door XA (S22)** and **R4c stage BGM (S23)**. Full states and audio stay under `build/`, never in git.
The prepared states live in `/home/chris/MML1-lane3/build/pc/r4-state/`. Run the commands from that checkout, or prepare
states in the checkout you use. Set `$P` to the presses in `docs/pc-port.md`, "Game-over jingle" (the full route, including
both initial START presses). Each preparation uses the instrumented interpreter with the SCPH-7001 BIOS; playback uses the
existing Redux binary, without rebuilding it.

For each part, start the recorder **first**, in one terminal, with the G935 sink at 100 % and other audio quiet. Run its playback
command in a second terminal. Stop the recorder with Ctrl-C after playback closes. Record all three parts; the jingle alone
cannot supply S22 or S23. Never use `--unlimited` for recording.

### R4a jingle (S20, state 14,580)

The [continuous R4a capture](#r4a-continuous-live-reference-m7-r4live1) supplies the S20 reference.
For the historical monitor diagnostic, prepare once (already captured by lane3, 21,161,385 bytes):

```sh
.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 \
    --out build/pc/r4-state/capture --log build/pc/r4-state/capture-redux.log \
    --save-state 14580 build/pc/r4-state/pre-jingle.state
```

This is 309 frames / 5.15 game seconds before `SsSepOpen` at 14,889. Record **20 game seconds**, including the jingle's tail:

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native parec -d alsa_output.usb-Logitech_G935_Gaming_Headset-00.analog-stereo.monitor --file-format=wav --rate=44100 --channels=2 --format=s16le build/pc/r4a-jingle.wav
```

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native .venv/bin/python tools/pc/r4_play.py -bios bin/pcsx-redux/Scph7001.bin
```

The r1 filename `build/pc/r4-redux.wav` means **R4a only** and remains accepted by `wet_compare.py --redux`; the new name
makes its role explicit. The default state and playback command remain compatible with r1.

### R4b door XA (S22)

Prepare at opening frame **9,850**, after New Game's confirmation and before the streamed door scene:

```sh
.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 \
    --out build/pc/r4-state/capture-door-xa --log build/pc/r4-state/capture-door-xa-redux.log \
    --save-state 9850 build/pc/r4-state/pre-door-xa.state
```

The captured state is 21,158,454 bytes. Playback supplies no pad input and leaves the door scene unskipped. Headless playback
first samples decoded XA at +240 vsyncs (4 game seconds). Record **50 game seconds** for the lead-in, XA and door scene:

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native parec -d alsa_output.usb-Logitech_G935_Gaming_Headset-00.analog-stereo.monitor --file-format=wav --rate=44100 --channels=2 --format=s16le build/pc/r4b-door-xa.wav
```

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native .venv/bin/python tools/pc/r4_play.py --part door-xa --state build/pc/r4-state/pre-door-xa.state --frames 3000 -bios bin/pcsx-redux/Scph7001.bin --log build/pc/r4-state/playback-door-xa.log
```

R4b is **to be compared by S22** for the XA start, CD volume and `CdMix` level. The headless verification samples advancing
XA sector positions with positive decoder frequency/sample count and logs the CD input volumes and four mixer coefficients.
These snapshots restart the SPU thread, so they are headless-only; the windowed recording path takes none. The 60-vsync sampling
is playback evidence, not S22's sector-resolution start-time comparison. No dedicated R4b WAV comparison tool exists yet.

### R4c stage BGM (S23)

Prepare at opening frame **10,350**, after `$P` skips the door scene with START at pass 4,400, before the first stage's BGM:

```sh
.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 \
    --out build/pc/r4-state/capture-bgm --log build/pc/r4-state/capture-bgm-redux.log \
    --save-state 10350 build/pc/r4-state/pre-bgm.state
```

The captured state is 21,158,439 bytes. The first stage is st00. Its `SsSepOpen`/`SsSepPlay` is at frame 10,499, 149 frames / 2.48 game seconds after
this state. Playback supplies no pad input, leaving the player standing. Record **90 game seconds** to include the first score
rewind (about 74 s after the music starts) and several seconds afterward:

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native parec -d alsa_output.usb-Logitech_G935_Gaming_Headset-00.analog-stereo.monitor --file-format=wav --rate=44100 --channels=2 --format=s16le build/pc/r4c-bgm.wav
```

```sh
PULSE_SERVER=unix:/run/user/1000/pulse/native .venv/bin/python tools/pc/r4_play.py --part bgm --state build/pc/r4-state/pre-bgm.state --frames 5400 -bios bin/pcsx-redux/Scph7001.bin --log build/pc/r4-state/playback-bgm.log
```

R4c is **to be compared by S23**, beside `build/pc/listen/stage1-bgm.wav` (`docs/pc-port/libsnd-libspu-stubs.md`, "Listening list (D9 S23)").
`libsnd_bgm.py` checks R5's event trace for S21; it does not compare R4c's monitored WAV. The 90-second playback verifies key-ons
and reaches past the expected first loop; its passive key-on samples alone do not prove an exact rewind tick.

### Playback verification and the user's window

The helper uses `-dynarec -no-debugger -softgpu -bios <absolute path>` and loads the full state on the first running vsync.
It uses private settings and scratch cards, unity stereo output and real-time pacing. The explicit BIOS overrides the user's
OpenBIOS preference. The binary used for the playback timings below aborted in Configuration > Emulation
(the BIOS text box lacked room for its NUL); local patch 0003 fixes that box and is included in the tap build. Relative BIOS, state and log paths resolve against the repository root.

**windowed mode not exercised by the lane; headless paced run passed**. The user will exercise the recording window.
R4a's headless unlimited run passed in 1.203 wall seconds for 20.000 game seconds; its paced run passed in 20.738 s. It sampled
the jingle key-on at playback frame 320 and reached state 9/6 at 814. R4b's paced run passed in 50.737 wall seconds for 50 game
seconds, with advancing decoded XA at +240/+300 vsyncs. R4c's paced run passed in 90.689 wall seconds for 90 game seconds,
sampling a changed score key-on mask `0x000003` at playback frame 177. Capture and playback details are in the lane's
`.team/m7-r4state1-r2-report.md`, with logs under `build/pc/r4-state/`. All use SCPH-7001 (US), printed identity 502224b6.
`--interpreter` remains available as a fallback. The monitored WAVs and the S20/S22 comparisons and S23 listening remain pending.

For **S20** use the [continuous R4a capture and comparison recipe](#r4a-continuous-live-reference-m7-r4live1).
If the opening key-on sample has already been measured in the native run, pass it as `KON`:

```
.venv/bin/python tools/pc/wet_compare.py --redux "$D/redux.wav" --redux-json "$D/redux-live/libsnd.json" \
  --native "$D/native.wav" --jingle-key-sample "$KON" --require
```

The ten-second window starts at `KON`, the zero-based sample index in the native WAV. The tool finds that window in R4a by the 10 ms
envelope's correlation, then judges the ruled tolerances
(2026-11-10): RMS per 100 ms within ±1 dB on each channel, and the long-term spectrum of each channel within ±3 dB in each of the 21
third-octave bands from 100 Hz to 10 kHz (per channel: a mono sum would cancel opposite-phase content; a band with no power in both
counts as equal). The last line is `wet-compare: PASS|FAIL (native A..B s)` and the exit code is 0/1, always
from the global RMS and band judgement, including when `--realign-ms` is enabled. The verdict describes measured agreement with the comparison capture.

`--start 228 --end 238` reproduces the former window as a secondary figure. The Redux offset is searched across the recording.
Checked with a 20 s native crop starting at 223 s used as a synthetic shortened recording: native 228.000 s aligned to crop
5.000 s, correlation 1.000, comparison PASS. This checks shortened-file alignment only, not Redux's audio fidelity.

**The absolute floor** (−60 dBFS, `--floor`). A 100 ms window where both levels are below it is counted, not judged (the noise of a
quiet recording decides nothing). A window with the native level at or above the floor and R4's below it **fails**, whatever the
difference and independent of the ±1 dB tolerance: a native reverb tail that goes on after Redux's has died out is not let through, even
at −59.8 dBFS against digital silence (m7-sndreverb2 r3; r2 clamped both levels to the floor and passed that window at +0.2 dB). A
window with R4 at or above the floor is judged within ±1 dB, a native level below the floor counting as the floor. The RMS line counts
the failing tail windows apart (`N with native above the floor against Redux below it (fail)`, with their native levels).

### R4a monitor result before the sample tap (m7-r4cmp1 r1)

The user's 2026-11-11 00:27 R4a recording is `build/pc/r4-redux.wav`: 2,408,448 frames, 54.613333 s,
44,100 Hz s16 stereo, recorded from the G935 monitor (the physical sink runs at 48 kHz). The native
`build/pc/s20-reverb.wav` has 11,279,917 frames, 255.780431 s. SHA-256, to identify the local inputs:

- monitor: `cd9ef0dffab3a53917091a83c19671363dbdc7fc8d4287e9b2ace8c005f5125d`;
- native: `39088ec91a9aebb6a0a0693f920052741decca5c9cffd4696a323acf1dc22e1b`.

Reproduce from the repository (both commands **FAIL**, exit 1; logs under `build/pc/r4cmp/`):

```sh
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4-redux.wav --native build/pc/s20-reverb.wav --start 228 --end 238 --require
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4-redux.wav --native build/pc/s20-reverb.wav --start 228 --end 238 --realign-ms 200 --require
```

| measurement (native minus Redux) | global alignment | local RMS alignment diagnostic |
|---|---|---|
| Native 228.000 s = Redux | 38.730 s, envelope correlation 0.920 | same global anchor |
| 100 ms RMS, floor −60 dBFS | 83/168 within ±1 dB, −4.38..+6.26 dB, mean +0.01 dB | 81/168 within ±1 dB, −4.78..+10.61 dB, mean +0.51 dB |
| Windows with both below floor | 32 | 32 |
| Left bands within ±3 dB | 21/21, −1.93..+1.75 dB | unchanged, globally aligned |
| Right bands within ±3 dB | 21/21, −0.57..+0.71 dB | unchanged, globally aligned |

`--realign-ms 200` re-finds a common stereo lag for each 100 ms RMS window, at 10 ms steps within ±200 ms
of the global anchor, using up to 1 s of surrounding envelope. Both channels retain that lag; there is no gain
normalisation or resampling. Constant contexts and numerical correlation ties prefer zero lag. Spectra retain
the original global segment: stitching shifted windows would add discontinuities. Lags here are −180..+200 ms,
correlations −0.013..0.999; 8/100 contexts hit the search boundary and 51/100 are below correlation 0.8
(including quiet contexts). This diagnostic does not recover missing samples or establish S20 acceptance.
The tool keeps the global RMS detail line and prints local RMS details separately, followed by
`local alignment result: N/M within ±1 dB (±R ms; diagnostic, not S20 acceptance)`.
The final line and exit code always reflect the global judgement: even 40/40 locally passing RMS windows
in the synthetic timing-step test leave `wet-compare: FAIL (native 0..4 s)` and exit 1 when the global RMS fails
(m7-r4cmp1 r2). This recording's local summary is
`local alignment result: 81/168 within ±1 dB (±200 ms; diagnostic, not S20 acceptance)`;
both commands above end `wet-compare: FAIL (native 228..238 s)` and exit 1.
The data do not distinguish output pacing/resampling from sequencer timing. The tests use a known 100 ms timing
step between two phrases, a gain error, an extra native tail, negative lags, file edges, constant envelopes and
exponential-tail correlation ties; passing the synthetic timing step does not validate this recording.

**Historical result (m7-r4cmp1 r1): no sample-exact capture was made.** The pinned Redux source revision is
`6a5223a169b6fff6001128f505c5906f586a424d` (`tools/redux.lock`, also the local checkout's HEAD).
The running binary's SHA-256 is `d61ea8aefe16304c7b9117dc920e1e47d3dd236e0c321816301c984d09b62737`
(the local binary can include the build script's patches). A headless Lua capability probe of that binary,
using a private empty configuration, scratch cards, the explicit retail BIOS and SDL's dummy driver, enumerated
`PCSX.SPU`: its sole member is `playAudio`, a function; the only audio/sound/SPU-named member of `PCSX` is
`SPU`. Log: `build/pc/r4cmp/api.log` (clean exit 0). The declared Lua interface
`src/spu/playbackffi.lua` and SPU interfaces `src/core/spu.h`, `src/spu/sdlaudio.h`, `src/spu/settings.h`
in the local pinned checkout expose playback, RAM/capture-buffer controls, settings and output queues, but no
mixed-output recorder. `resetCaptureBuffer` concerns the PS1's partial voice/CD capture buffers, not a stereo
post-main-volume WAV. No SPU DSP implementation was consulted or copied for this work.

**Proposal at m7-r4cmp1 r1; superseded by the implementation below.** Add an opt-in binary PCM/WAV writer at the
producer of the final 44,100 Hz s16 stereo frames: after the emulated main-volume scale and final saturation,
before enqueueing into the host output path (before host gain, pacing, skipping, SDL conversion and the sound
card). Add start/stop controls usable on state load and shutdown, plus a monotonically increasing sample count,
short-write/error reporting and WAV size finalisation. State load must stop/join the producer, discard the old
capture, then arm the writer before restarting; writing from a Lua vsync callback would miss samples. Preserve
the existing SPU arithmetic and pacing. For S20, verify the jingle has no CD contribution and capture that final
voice-plus-reverb stream, at unity host volume; write `build/pc/r4a-redux-spu.wav`. Native's matching tap is
`pc_spu_render` output in `src/pc/sdl/audio.c`'s `sink_render` → `pc_audio_put` → `pc_wav_write`: after main
volume and saturation (`src/pc/spu/mix.c`), before its device ring/rate control.

The public sink interface has **two** input streams (`SDLAudio::feedStreamData`, stream 0 voices, stream 1 CD),
so a generic SDL call interception or a dump of only one queue cannot be assumed to include the complete game
mix. Before extending this patch to S22, establish where the CD stream and voices can be captured together at
44,100 Hz after the emulated gains, preserving their sample indices and final saturation. The exact insertion
site and cross-stream handling require a separate, authorised local Redux change; an enqueue boundary alone
does not prove the desired tap point. Validate sample counts, no duplicate/missing frames at state load,
silence, a known tone, and repeat captures before judging the game recording. No existing binary was replaced,
and `make redux` was not run.

**Tail 235.5..237.5 s: unresolved.** No sample-exact WAV exists, so neither per-channel nor per-band tail
measurements from that source are available. The dispatcher's supplied monitor analysis found the 236 s tail
at lag −45 ms, correlation 0.98, native −48.9 dBFS versus Redux −44.5 dBFS (−4.4 dB); 237 s was about −84 dBFS
in both. These are monitor measurements, not new SPU-tap results. A correlation-selected lag through an
exponential decay is particularly ambiguous: changing time changes level while correlation can remain 1.
Thus even a high tail correlation cannot establish a 4.4 dB wet-gain error without a trusted time reference.

R1 records both output registers as 0x4080 through the jingle, equal to native (above); that rules out the
previous missing-depth-store defect as the explanation, but is no audio-gain measurement. A 4.4 dB difference
would be a factor of about 1.66 in amplitude, not an implied register correction. R3's 648/648 APF cells and
324/324 SAME/DIFF pairs support the documented COMB/APF and IIR computations locally; its aggregate work-area
power difference was −0.40 dB, with uncertain sample timing. They do not measure the final output filter or
mixer. Output FIR order/rounding, saturation, input history and timing remain unresolved; **no stage is
identified as faulty and no DSP fix is proposed from the monitor**. Follow-up: implement/validate the tap,
compare the complete jingle and 235.5..237.5 s tail per channel and band, and only then isolate a surviving
difference with stage measurements. Keep “reverb unverified”.

**R4b/R4c remain useful.** This run does not make the user's door-XA and BGM monitor recordings unnecessary.
A validated complete-mix tap could replace their numerical reference recordings for S22/S23, while monitoring
still exercises audible device output and supplies listening evidence. That tap was unavailable in the binary used for
this historical monitor comparison; patch 0004 below now supplies it.

### Emulated-clock mixed WAV tap (m7-r4tap1 r1)

Local patch `tools/redux-patches/0004-spu-cycle-wav.patch` applies after 0001–0003 to
`PCSX_REDUX_COMMIT=6a5223a169b6fff6001128f505c5906f586a424d`. It is opt-in through
`MML_REDUX_SPU_WAV=PATH`; `r4_play.py --headless --spu-wav FILE` supplies a private scratch path,
checks the finalized WAV and completion log, then atomically publishes FILE under `build/`.
Inherited tap environment is removed. Headless playback selects SDL's dummy driver; no sound card is used.

This is an explicit reference mode, with a scheduling and mixer change inside Redux. The ordinary binary's
voice/reverb producer (`src/spu/spu.cc`, `SPU::impl::MainThread`) runs in host-paced batches of 45 samples;
CD/XA is separately enqueued by `src/spu/xa.cc`, `FeedXA`, and the two first meet in SDL's host callback.
That callback cannot provide this reference. In capture mode `syncCapture` advances the existing synthesis
one sample per 768 emulated CPU cycles (33,868,800 Hz / 44,100 Hz), before SPU register/DMA accesses,
CD feeds and counter updates. It bypasses both host streams and host pacing. `CDRom::attenuate`
(`src/core/cdrom.cc`) applies the CD-controller coefficients before `FeedXA`; `FeedXA` resamples and queues
the already attenuated decoded stereo frames for that same
sample clock. `captureFrame` consumes one CD frame (zero on an empty queue), applies signed SPU CD-input
gain when enabled, adds it to the unclipped voice-plus-reverb accumulators, saturates to s16, applies the
fixed signed main-volume gain, saturates again, and writes little-endian stereo PCM. Host volume,
resampling, fast-forward skipping and underruns do not enter the file. CDDA uses the same `FeedXA` route.
Main and CD gain were previously unimplemented in this Redux mixer; the patch implements them in this
mode, rather than claiming to dump the unchanged device stream. Main-volume sweep and CD reverb are
explicit failures: this reference is valid only for captures that do not exercise those unsupported paths.

`SPU::impl::load` arms the writer after register restoration, at the loaded CPU cycle; the first sample is
one sample period later. Loading again replaces the capture. `close` drains elapsed cycles and finalizes
the WAV size; open/write/seek/close errors fail the process. Taking a save-state for XA evidence does not
restart synthesis or reset the file. Existing save-state interpolation/reverb-history limitations remain;
these prepared states precede the sounds being measured. Sample-exact here describes repeatable output
indices on Redux's emulated clock, not verified equality to physical SPU output.

`spu-wav: complete` also reports `cd_frames` (frames queued), `cd_used` (frames dequeued,
including silence or disabled CD input), and `cd_max_depth` (peak frames waiting). The runner checks
these counts; `--part door-xa` requires `cd_used > 0`. Consumption proves that the capture exercised
the CD path, not that every consumed sample was audible. Queue depth divided by 44,100 is its delay:
a 2,352-frame burst is 53.333 ms. It can retain a backlog across feed boundaries; the counters are
needed before interpreting XA onset as the decoder's onset. Redux's `src/core/sstate.cc` calls
`playADPCMchannel(&m_xa)` after `SPU::impl::load`, replaying the last saved decoded XA block into the
fresh capture queue. A prepared state can therefore begin with replayed CD audio. S22 must distinguish
that replay and queue delay from a native start error; these counters do not establish S22 acceptance.

`--spu-parts FILE` additionally enables private `MML_REDUX_SPU_PARTS` output and per-key `spu-key:`
lines. Each stereo frame has eight little-endian signed 32-bit values: L dry, L wet, L CD, L main gain,
then the same four for R. Dry is the voice sum; wet already includes reverb output gain and CD already
includes SPU CD input gain. All three precede final saturation and main gain. The runner checks exactly
32 bytes per WAV frame and publishes the validated sidecar. A key line's `sample` is the number of
frames rendered before the KON write; start address, pitch, both ADSRs and both voice volumes identify
the note independently of its allocated physical voice. This measures register-write timing, not audible
onset. The sidecar is diagnostic; the complete WAV remains the acceptance input.

The tests execute the patch's added final-mix/writer functions with supplied voice/reverb sums and CD
frames, independent of its DSP: silence, CD gain, addition before clipping, main gain, negative rounding,
clock boundaries, header finalization and rejected unsupported modes. Runner tests reject incomplete,
truncated or clock-inconsistent files, protect inputs/old results, and isolate the capture environment.

**Captures (2026-11-11).** Final build command: `ulimit -v 4194304; REDUX_NO_CGROUP=1 JOBS=8 nice -n 19 make redux`.
Build PASS (exit 0), completed at 02:07:26 PST; 74 patch/runner/final-mix tests passed after the build.
The systemd user service was unavailable; no system setting changed. Patch 0003 is included verbatim from the
orchestrator's existing patch. The final build includes patch 0004's whitespace normalization; its verified Redux
source tree is `a778c3297ce7968172064c8f384497fa5d8b4144`. All four captures below were rerun with that binary
and reproduced the earlier WAV hashes, comparison and tail results exactly.

```sh
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --spu-wav build/pc/r4a-redux-spu.wav --log build/pc/r4tap/r4a.log
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --spu-wav build/pc/r4tap/r4a-repeat.wav --log build/pc/r4tap/r4a-repeat.log
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --state build/pc/r4-state/pre-door-xa.state --part door-xa --frames 3000 --spu-wav build/pc/r4b-redux-spu.wav --log build/pc/r4tap/r4b.log --timeout 180
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --state build/pc/r4-state/pre-bgm.state --part bgm --frames 5400 --spu-wav build/pc/r4c-redux-spu.wav --log build/pc/r4tap/r4c.log --timeout 240
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4a-redux-spu.wav --native build/pc/s20-reverb.wav --start 228.0 --end 238.0
```

Every capture is 44,100 Hz, stereo, signed 16-bit PCM with a finalized 44-byte header. The runner checks
`frames == floor((exit_cycle - load_cycle) / 768)` and duration within 1% of the nominal vsync count / 60.
Here the measured rate is about 735 samples/vsync (the small nominal-duration difference is recorded, not corrected).

| capture | vsyncs | elapsed CPU cycles | stereo frames | seconds | bytes |
|---|---:|---:|---:|---:|---:|
| R4a | 1,200 | 677,277,592 | 881,871 | 19.997074830 | 3,527,528 |
| R4b | 3,000 | 1,693,194,010 | 2,204,679 | 49.992721088 | 8,818,760 |
| R4c | 5,400 | 3,047,749,199 | 3,968,423 | 89.986916100 | 15,873,736 |

SHA256 of the complete WAVs (not payloads):

- R4a and its repeat: `8101c0a634d01a5efb7441b73d4f729701f023e3cfb7eec3730260d7eb61a973`.
- R4b: `5a0f3653b4e8d26189b7edfe8bbb3f1da48cea37bbad6aa1c633ef7e425d5ed4`.
- R4c: `0255702a08854c1e0b36b4152234c8d50b69e5ac7834fe191d0e6b49bf80f44c`.
- Native S20 input: `39088ec91a9aebb6a0a0693f920052741decca5c9cffd4696a323acf1dc22e1b`.

Both R4a files are byte-identical. A reproducible onset definition, the first stereo frame at or after 5.0 s
with `max(abs(L), abs(R)) >= 256`, gives **234,561 (5.318843537 s)** in both. The preceding background is
not digital silence; the known-input harness separately verifies an all-zero supplied frame produces two zero samples.
The sampled jingle key is frame 320 in both runs. R4b has advancing decoded XA sectors at frames 240 and 300;
R4c has its stage-BGM key at frame 177. All three report main `0x3fff,0x3fff`, wet `0x4080,0x4080`, CD
`0x7ffe,0x7ffe`, SPUCNT `0xc081`, with no sampled changes; the tap also checks unsupported modes at every
output sample. R4b/R4c are metadata only here: no S22/S23 acceptance is claimed.

**R4a global result: `wet-compare: FAIL (native 228..238 s)` (exit 1).** The single global envelope anchor is
native 228.000 s = Redux 5.170 s, correlation **0.985089**. Of 167 judged channel/100 ms RMS windows,
**122 are within ±1 dB**, range **−1.64..+3.69 dB**, mean **+0.40 dB**; 33 windows have both below −60 dBFS,
and one has native −58.19 dBFS against Redux below the floor (failure). All **21/21** third-octave bands per
channel meet ±3 dB: L **−0.39..+1.52 dB**, R **−0.42..+0.95 dB**. No local lag or level adjustment changes
that judgement. The improvement over the monitor capture does not turn this into an S20 pass.

**Tail 235.5..237.5 s.** Keep the same global anchor: Redux **12.67..14.67 s**, no tail re-alignment or gain
normalization. RMS (native, Redux, native minus Redux): L **−31.5885, −32.7283 dBFS, +1.1399 dB**;
R **−27.8107, −28.4441 dBFS, +0.6335 dB**. Half-second delta pairs (L/R), starting 235.5, 236.0, 236.5,
237.0 s: **+1.152/+0.612**, **+0.206/+2.508**, **+0.008/+2.577**, **+0.029/−0.176 dB**.
The 236.5 and 237.0 s intervals are below the −60 dBFS acceptance floor on both channels.

Tail third-octave energy differences, native minus Redux, dB (the same 8192-sample Hann Welch estimate,
50% overlap, as the global comparison; all 21 bands per channel within ±3 dB):

| Hz | L | R |
|---:|---:|---:|
| 100 | -0.145 | +0.125 |
| 125 | -0.013 | +1.180 |
| 160 | +2.083 | -0.969 |
| 200 | -0.176 | -1.524 |
| 250 | -0.124 | +0.038 |
| 315 | +0.508 | +1.455 |
| 400 | +1.847 | +2.219 |
| 500 | -0.179 | +1.198 |
| 630 | +1.330 | -0.228 |
| 800 | +1.295 | +0.374 |
| 1000 | -0.315 | +0.737 |
| 1250 | +0.904 | +0.058 |
| 1600 | -0.271 | -0.138 |
| 2000 | +0.060 | +0.227 |
| 2500 | +0.214 | -0.251 |
| 3150 | -0.211 | -0.587 |
| 4000 | -0.299 | -0.219 |
| 5000 | +0.082 | -0.313 |
| 6300 | +0.098 | +0.168 |
| 8000 | +0.102 | +0.071 |
| 10000 | -0.029 | -0.013 |

Reproduce the tail from the existing inputs with the comparison's own functions (no new alignment criterion):

```sh
.venv/bin/python - <<'PYTHON'
import math, struct, sys, wave
sys.path.insert(0, 'tools/pc')
import wet_compare as w

def read(path, lo, hi):
    with wave.open(path) as f:
        assert f.getparams()[:3] == (2, 2, w.RATE)
        f.setpos(round(lo*w.RATE))
        raw = f.readframes(round((hi-lo)*w.RATE))
    v = struct.unpack(f'<{len(raw)//2}h', raw)
    return v[::2], v[1::2]

n = read('build/pc/s20-reverb.wav', 228, 238)
r = read('build/pc/r4a-redux-spu.wav', 0, 19.997074830)
offset, correlation = w.align(w.envelope(*n), w.envelope(*r))
a = offset*w.ENV
print('Redux anchor', a/w.RATE, 'correlation', correlation)
for ch in range(2):
    x = n[ch][round(7.5*w.RATE):round(9.5*w.RATE)]
    y = r[ch][a+round(7.5*w.RATE):a+round(9.5*w.RATE)]
    print('LR'[ch], 'RMS dBFS', w.db(w.rms(x)), w.db(w.rms(y)))
    px, py = w.bands(w.spectrum(x)), w.bands(w.spectrum(y))
    print(list(zip(w.CENTRES, [10*math.log10(u/v) for u,v in zip(px,py)])))
PYTHON
```

The former ~4 dB monitor-tail difference **does not persist** in this reference. No stage is identified for
that former offset, and no gain/DSP correction follows from it. R1's equal `0x4080` output registers exclude
a programmed wet-output gain mismatch; R3's 648/648 APF cells and 324/324 SAME/DIFF pairs support those
local operations, but neither prove the full history nor attribute the remaining time-varying RMS failures.
A follow-up should investigate the remaining global RMS differences; no native source changed in this task.


### R4a component attribution (m7-r4cmp2 r1)

The component experiment leaves R4a **FAIL: 122/167** judged channel-windows within ±1 dB;
33 channel-windows are below the −60 dBFS floor on both sides. Both spectra still pass 21/21 bands.
The corrected counterfactual attribution (`m7-r4dry1-r1`, r4cmp2 review finding 1) gives
**35 c (wet output), 9 c (both), 1 b/a candidate, 0 e**. Replacing native wet with Redux wet
brings **44/45** within the floor/±1 dB rule; replacing dry+CD brings 10/45 within it
(9 pass both swaps). Each swap reconstructs samples with both saturations and the receiving
main gain: wet-swap = native dry+CD, Redux wet, native gain; dry-swap = Redux dry+CD,
native wet, Redux gain. The nine both-swap rows are ambiguous; this locates wet-path sensitivity,
not exclusive causation or a reverb-core defect. The sole dry-only candidate is **234.3 R**
(wet-swap −1.08 dB, dry-swap −0.13 dB). CD is exactly zero in all 45 failures.
No native DSP change follows; the render stays **reverb unverified**.

`tools/pc/native_sound_probe.py` builds a diagnostic executable using scratch copies of the native
mixer and a key-on wrapper, with the production compiler/link flags and production runtime archive.
It preserves the original DSP statements and leaves production sources/objects untouched. The diagnostic
and control full-route WAVs are byte-identical. The measured jingle (228–238 native seconds) is also
byte-identical to the earlier R4a native jingle, despite the intervening XA queue fix elsewhere in the route.
`tools/pc/r4_attrib.py` verifies every captured frame reconstructs its WAV with the actual two saturation
steps and main gain, then uses `wet_compare.py`'s unchanged global anchor, floor and windows.
Individual component dB deltas exclude intermediate saturation and are diagnostics, not additive powers.

The 38 jingle key records pair by full programmed note identity, in 15 groups, with no unmatched records
inside the compared intervals. With native 228.000 s aligned to Redux 5.170 s (correlation 0.985089),
KON offsets range from −10 to +32 samples (−0.227 to +0.726 ms). The declared diagnostic threshold
is N = 441 samples (10 ms, the global alignment grid): no group exceeds it. The total
spread across the groups is only 42 samples; absolute offsets inherit the global anchor's quantization.
This does not exclude sub-threshold phase differences
or claim that jitter caused none of the mixed failures. The S18/S21 `libsnd_live.py --require-evidence`
companion trace check passes, with all 15 group tick offsets zero; the known group-9 voice allocation
difference remains. Sample offsets are measured afresh at the mixer API/KON writes rather than inferred
from those coarser ticks. K9 has native/Redux voice pairs 7/11, 11/12, 14/14; comparing physical voice
numbers alone would mismatch two notes.

The final reference uses patched tree `d4a9dd0a9fd46f11edf7d33692a59f3cb000f1d1` (the pin plus
0001–0004; expected and actual trees agree). R4a and its repeat have identical WAV and sidecar bytes;
the WAV also equals the original r4tap1 R4a WAV. Component reconstruction is exact over 529,200 native
frames and all 881,871 Redux frames. SHA-256:

| File | SHA-256 |
|---|---|
| native diagnostic/control full WAV | `4c92f81234db02363ab1ff2ace6f60ec239632d242b7785c4fe5e08e475229cc` |
| native parts | `5adbb985ad8fd693cab378d512f420171c2a52641d4c9c81ed1e7dac6f9c8691` |
| Redux R4a WAV | `8101c0a634d01a5efb7441b73d4f729701f023e3cfb7eec3730260d7eb61a973` |
| Redux R4a parts | `e6d8ff6f18beb10a474d05c4c9d8b35cb8e4f5b201e867683b48374ef3f35736` |

The final door-XA 3,000-vsync capture reports `frames=2204679 cd_frames=2053296 cd_used=2052513
cd_max_depth=2352`: 53.333 ms peak queue depth, with 783 frames remaining at completion. Its CD
component is nonzero in 2,006,351 frames, first at sample 0, peak 30,995 before main gain; the WAV
SHA-256 is `5a0f3653b4e8d26189b7edfe8bbb3f1da48cea37bbad6aa1c633ef7e425d5ed4`. The jingle
capture instead reports `cd_frames=9408 cd_used=9408 cd_max_depth=9408` (213.333 ms peak depth),
but its post-CD-gain CD component is zero for the entire file. Queue consumption alone is not audible
CD evidence. Door sample 0 includes the save-state replay described above; no S22 start/level verdict
is made here.

Reproduce after the current native build and the prepared R4 state, using the press script `$P` in
`docs/pc-port.md`, "Game-over jingle with reverb":

```sh
ulimit -v 4194304
REDUX_NO_CGROUP=1 JOBS=8 nice -n 19 make redux
.venv/bin/python tools/pc/native_sound_probe.py --out build/pc/r4cmp2/pc_game_probe --parts build/pc/r4cmp2/native.parts --start 10010700 --end 10539900
.venv/bin/python tools/pc/game_run.py --program build/pc/r4cmp2/pc_game_probe --frames 7600 --timeout 1500 --log build/pc/r4cmp2/native.log $P --trace-state -- --trace-sound --audio-wav build/pc/r4cmp2/native.wav
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --spu-wav build/pc/r4cmp2/redux.wav --spu-parts build/pc/r4cmp2/redux.parts --log build/pc/r4cmp2/redux.log
.venv/bin/python tools/pc/r4_attrib.py --native-wav build/pc/r4cmp2/native.wav --native-parts build/pc/r4cmp2/native.parts --native-log build/pc/r4cmp2/native.log --redux-wav build/pc/r4cmp2/redux.wav --redux-parts build/pc/r4cmp2/redux.parts --redux-log build/pc/r4cmp2/redux.log
.venv/bin/python tools/pc/wet_compare.py --native build/pc/r4cmp2/native.wav --redux build/pc/r4cmp2/redux.wav --start 228 --end 238 --require
```

The last comparison is expected to exit 1 (the measured acceptance failure). Attribution exit 0 means
the diagnostic inputs were valid, not that the audio passed. The complete 45-window table below is regenerated from the existing sidecars by the corrected
classifier; the 15-key-group table is unchanged; times are on the native and Redux WAV clocks, mix Δ is native minus Redux dB. The key
column is the latest group by the window end, not a claim of causation. "Inactive" means both below
−60 dBFS. Class c locates wet output, not a defect in the reverb core.

| Key group | Native sample (s) | Redux sample (s) | Offset samples (ms) | Native/Redux voices |
|---|---|---|---|---|
| K1 | 10061263 (228.146553) | 234458 (5.316508) | +2 (+0.045) | 0/0, 1/1, 2/2 |
| K2 | 10061998 (228.163220) | 235205 (5.333447) | -10 (-0.227) | 3/3, 4/4 |
| K3 | 10065673 (228.246553) | 238865 (5.416440) | +5 (+0.113) | 5/5 |
| K4 | 10069348 (228.329887) | 242554 (5.500091) | -9 (-0.204) | 6/6 |
| K5 | 10073758 (228.429887) | 246963 (5.600068) | -8 (-0.181) | 7/7 |
| K6 | 10111978 (229.296553) | 285178 (6.466621) | -3 (-0.068) | 2/2, 5/5, 6/6 |
| K7 | 10112713 (229.313220) | 285900 (6.482993) | +10 (+0.227) | 8/8, 9/9, 10/10 |
| K8 | 10149463 (230.146553) | 322645 (7.316213) | +15 (+0.340) | 11/11, 12/12, 13/13 |
| K9 | 10150198 (230.163220) | 323392 (7.333152) | +3 (+0.068) | 7/11, 11/12, 14/14 |
| K10 | 10186948 (230.996553) | 360137 (8.166372) | +8 (+0.181) | 2/2, 5/5, 6/6 |
| K11 | 10188418 (231.029887) | 361607 (8.199705) | +8 (+0.181) | 8/8, 9/9, 10/10 |
| K12 | 10225168 (231.863220) | 398351 (9.032902) | +14 (+0.317) | 1/1, 4/4, 7/7 |
| K13 | 10225903 (231.879887) | 399074 (9.049297) | +26 (+0.590) | 11/11, 12/12, 13/13 |
| K14 | 10262653 (232.713220) | 435819 (9.882517) | +31 (+0.703) | 5/5, 6/6, 9/9 |
| K15 | 10264123 (232.746553) | 437288 (9.915828) | +32 (+0.726) | 5/5, 10/10, 14/14 |


| Native / Redux window (s) | Ch | Mix Δ dB | Class | Dry Δ dB | Wet Δ dB | Wet-swap Δ dB | Dry-swap Δ dB | CD peak | Key |
|---|---|---:|---|---:|---:|---:|---:|---:|---|
| 229.0–229.1 / 6.17–6.27 | L | +1.31 | c (wet output) | -0.09 | +1.25 | -0.03 | +1.32 | 0 | K5 |
| 229.1–229.2 / 6.27–6.37 | L | +1.00 | c (both) | -0.11 | +1.35 | +0.06 | +0.93 | 0 | K5 |
| 229.6–229.7 / 6.77–6.87 | L | -1.31 | c (wet output) | -0.20 | -1.47 | -0.06 | -1.16 | 0 | K7 |
| 229.8–229.9 / 6.97–7.07 | L | +1.02 | c (both) | +0.06 | +0.70 | +0.35 | +0.79 | 0 | K7 |
| 230.1–230.2 / 7.27–7.37 | L | +1.73 | c (wet output) | +0.07 | +2.24 | +0.15 | +1.68 | 0 | K9 |
| 230.5–230.6 / 7.67–7.77 | L | +2.53 | c (wet output) | +0.50 | +4.34 | +0.18 | +2.24 | 0 | K9 |
| 230.6–230.7 / 7.77–7.87 | L | +2.98 | c (wet output) | +0.49 | +3.99 | +0.09 | +2.86 | 0 | K9 |
| 230.7–230.8 / 7.87–7.97 | L | +2.42 | c (wet output) | +0.13 | +2.96 | +0.03 | +2.20 | 0 | K9 |
| 230.8–230.9 / 7.97–8.07 | L | +2.49 | c (wet output) | +0.23 | +3.35 | +0.21 | +2.30 | 0 | K9 |
| 230.9–231.0 / 8.07–8.17 | L | +2.26 | c (wet output) | +0.48 | +2.34 | +0.20 | +2.01 | 0 | K10 |
| 231.0–231.1 / 8.17–8.27 | L | +1.19 | c (wet output) | +0.33 | +1.63 | +0.12 | +1.07 | 0 | K11 |
| 231.1–231.2 / 8.27–8.37 | L | +1.17 | c (both) | +0.20 | +1.48 | +0.20 | +0.93 | 0 | K11 |
| 231.2–231.3 / 8.37–8.47 | L | +1.55 | c (wet output) | +0.19 | +1.38 | +0.34 | +1.08 | 0 | K11 |
| 231.3–231.4 / 8.47–8.57 | L | +1.17 | c (both) | -0.01 | +1.13 | +0.22 | +0.66 | 0 | K11 |
| 231.6–231.7 / 8.77–8.87 | R | -1.10 | c (both) | -0.59 | -0.88 | -0.41 | -0.53 | 0 | K11 |
| 231.7–231.8 / 8.87–8.97 | L | +1.33 | c (wet output) | -0.10 | +3.20 | -0.10 | +1.41 | 0 | K11 |
| 231.7–231.8 / 8.87–8.97 | R | -1.24 | c (both) | -0.62 | -0.25 | -0.30 | -0.84 | 0 | K11 |
| 231.8–231.9 / 8.97–9.07 | L | +2.78 | c (wet output) | -0.08 | +4.71 | -0.07 | +2.73 | 0 | K13 |
| 231.9–232.0 / 9.07–9.17 | L | +1.70 | c (wet output) | +0.06 | +3.48 | -0.06 | +1.64 | 0 | K13 |
| 232.3–232.4 / 9.47–9.57 | R | +1.18 | c (wet output) | +0.57 | +2.35 | +0.03 | +1.38 | 0 | K13 |
| 232.9–233.0 / 10.07–10.17 | L | +1.39 | c (wet output) | +0.08 | +2.62 | -0.03 | +1.47 | 0 | K15 |
| 233.0–233.1 / 10.17–10.27 | L | +2.14 | c (wet output) | +0.20 | +3.17 | -0.40 | +2.39 | 0 | K15 |
| 233.2–233.3 / 10.37–10.47 | R | +1.98 | c (wet output) | +0.32 | +2.47 | +0.33 | +1.46 | 0 | K15 |
| 233.7–233.8 / 10.87–10.97 | L | -1.22 | c (both) | -0.18 | -0.64 | -0.32 | -0.17 | 0 | K15 |
| 233.8–233.9 / 10.97–11.07 | L | -1.57 | c (wet output) | -0.23 | -0.77 | -0.16 | -1.76 | 0 | K15 |
| 233.9–234.0 / 11.07–11.17 | L | -1.64 | c (wet output) | -0.35 | -0.58 | -0.42 | -1.63 | 0 | K15 |
| 234.0–234.1 / 11.17–11.27 | L | -1.28 | c (both) | -0.32 | -0.03 | -0.52 | -0.89 | 0 | K15 |
| 234.0–234.1 / 11.17–11.27 | R | +1.18 | c (wet output) | +0.88 | +2.07 | -0.47 | +1.65 | 0 | K15 |
| 234.1–234.2 / 11.27–11.37 | R | +1.30 | c (wet output) | +0.59 | +2.41 | -0.11 | +1.42 | 0 | K15 |
| 234.2–234.3 / 11.37–11.47 | L | +1.18 | c (wet output) | -0.01 | -0.33 | -0.28 | +1.17 | 0 | K15 |
| 234.3–234.4 / 11.47–11.57 | L | +1.22 | c (wet output) | -0.04 | +1.39 | +0.02 | +1.38 | 0 | K15 |
| 234.3–234.4 / 11.47–11.57 | R | -1.36 | b/a candidate | -0.77 | +0.84 | -1.08 | -0.13 | 0 | K15 |
| 235.1–235.2 / 12.27–12.37 | L | +1.42 | c (wet output) | -0.10 | +2.64 | -0.17 | +1.48 | 0 | K15 |
| 235.2–235.3 / 12.37–12.47 | L | +2.54 | c (wet output) | +0.18 | +3.50 | +0.10 | +2.40 | 0 | K15 |
| 235.2–235.3 / 12.37–12.47 | R | -1.05 | c (both) | -0.59 | -0.39 | -0.66 | -0.50 | 0 | K15 |
| 235.3–235.4 / 12.47–12.57 | L | +3.69 | c (wet output) | +0.26 | +4.04 | -0.41 | +3.60 | 0 | K15 |
| 235.4–235.5 / 12.57–12.67 | L | +3.51 | c (wet output) | +0.12 | +4.35 | -0.10 | +3.78 | 0 | K15 |
| 235.5–235.6 / 12.67–12.77 | L | +2.07 | c (wet output) | +0.24 | +3.10 | -0.25 | +1.97 | 0 | K15 |
| 235.8–235.9 / 12.97–13.07 | R | +1.27 | c (wet output) | +0.44 | +1.70 | -0.64 | +1.60 | 0 | K15 |
| 235.9–236.0 / 13.07–13.17 | R | +1.96 | c (wet output) | +1.22 | +2.28 | -0.76 | +2.35 | 0 | K15 |
| 236.0–236.1 / 13.17–13.27 | R | +2.46 | c (wet output) | +0.89 | +2.52 | -0.34 | +2.63 | 0 | K15 |
| 236.1–236.2 / 13.27–13.37 | R | +2.61 | c (wet output) | inactive | +2.61 | +0.00 | +2.61 | 0 | K15 |
| 236.2–236.3 / 13.37–13.47 | R | +2.69 | c (wet output) | inactive | +2.68 | +0.00 | +2.69 | 0 | K15 |
| 236.3–236.4 / 13.47–13.57 | R | +2.53 | c (wet output) | inactive | +2.52 | +0.00 | +2.53 | 0 | K15 |
| 236.4–236.5 / 13.57–13.67 | R | +2.82 | c (wet output) | inactive | +2.79 | +0.00 | +1.81 | 0 | K15 |


The displayed +1.00 dB failure exceeds +1 dB before rounding.

The wet replacement passes in 44/45 failures, including nine where both replacements pass.
This prioritizes wet input/history investigation; it does not establish a production defect.
The 35 wet-only rows include 230.6 L (+2.98 → wet-swap +0.09 / dry-swap +2.86 dB),
235.3 L (+3.69 → −0.41 / +3.60), and 233.9 L (−1.64 → −0.42 / −1.63).

- `m7-r4wet1` (next lane task, formerly proposed `m7-r4wet-input1`): first separate the
  EON voice sum entering reverb from its history/state and operations around K9 and
  235.3–235.5 L. Existing R3 cell agreement does not establish full-path equivalence.
- `m7-r4dry1` (this follow-up, formerly proposed `m7-r4dry-phase1`): restrict per-note dry,
  ADSR, key-off and reuse diagnosis to **234.3 R**, at most 45 minutes, with no fitted local phase.

### S19 and S20: where the volume scale stops

S19 (`m7-sndfix2-r1`, R2 `r2_vol`) fixed the output volume's scale only. It is `v * 7FFFh / 7Fh` computed in 32 bits and stored in 16,
with no clamp: 7Fh → 7FFFh, 80h → 8101h, FFh → 0100h, 7FFFh → 0, -1 → FEFEh. `SsSetRVol` and `SsUtSetReverbDepth` both use it.
`libsnd.c` `rvol_level` computes it, and native `SsSetRVol` writes it. Native `SsUtSetReverbDepth` still records its arguments
only, so the second call of the game's pair (both 0x40) leaves the level unchanged. S20 owns the rest:

- `SsUtSetReverbDepth`'s own store of the output volume;
- the type change zeroing `vLOUT`/`vROUT` and toggling the enable;
- the presets and the work area;
- the core.

## Status: acknowledged deviation against Redux

**R-Q4 (2026-11-28):** S20 uses [continuous CPU-clocked Redux with patch 0007](#r4a-continuous-live-reference-m7-r4live1)
because it agrees with the console's terminal ENDX and ENVX reads (R-Q3 disc v3).
**R-Q6 (user, 2026-11-29):** S20 is closed as an acknowledged deviation against the Redux emulator. The 1.0 audio sign-off is the [user’s S23 listening check](pc-port/libsnd-libspu-stubs.md#listening-list-d9-s23).
The [cadence comparison](#s20-reference-cadence-m7-s20scale1) measured 151/166 archived and 149/166 fresh RMS
channel-windows within ±1 dB, with 21/21 bands per channel within ±3 dB in both captures. The opening KON
store-phase residual is 12 samples (0.27 ms), and the fresh Redux capture has two extra left-channel misses from
changes in its dry and wet components. Further investigation is optional after 1.0.

The studies below record their diagnostic verdicts under the original tolerances.

The registers (R1), work area's cells (R3), and emulated-clock mixed audio (R4 tap) are measured (above).
The route measured for `m7-reverbpar1-r1` failed the then-prescribed native 228–238 s comparison: **15/122 active RMS channel-windows pass, 107 fail, 78 are quiet; bands 20/21 per channel**. Its jingle starts 318 vblanks (5.3 s) earlier than the old capture; the fixed window now clips the phrase. A separate retimed 222.7–232.7 s diagnostic reproduces **122/167 RMS windows and 21/21 bands per channel**, still FAIL. The user had required a comparison PASS on 2026-11-26 at 22:15. R-Q6 superseded that release requirement.

The zero-history study below finds synthetic DIFF/comb/APF saturation differences requiring a hybrid-rule decision, but the **directly observed actual dynarec reference input** produces exact native/Redux RAM, FIR, phase/cursor and wet output for all 800000 frames, from both zero history and a common captured live state. The previous EON reconstruction differs from that actual input in 347764 frames. With actual reference input substituted into native, a diagnostic resolves 44 of the original 45 RMS failures but introduces five others. These results move the next investigation to input routing/scheduling and the remaining dry timing, without establishing a native reverb-core defect. Against a live-send reference R4a gives 153/167 (m7-r4ref1: the DSP matches Redux bit for bit, the reverb send differs). **m7-r4latch1 (user ruling 2026-11-27):** the send is now latched at each key on's sample ([R]); the production latch replays Redux's whole R4a capture exactly (881,871/881,871 masks and wet frames), and the comparator at that revision printed `wet-compare: FAIL (native 228..238 s)` (15/122; retimed 122/167, unchanged: in this route the latch is byte-identical to the live read). The next divergence is the send of the jingle's opening notes, which in Redux depends on whether a sample boundary falls between the tick's KON and EON stores ("The reverb send: key-on latch"). The DSP stayed unchanged in that study. The native render, jingle window 228.0..236.5 s of `build/pc/gover-reverb.wav`
against the dry `gover-no-reverb.wav`: RMS per second +26 % to +37 %, 192 of 749,700 samples at the post-main-volume ceiling
(the dry one 0), and a tail after the jingle (236 s: 41 dry, 503 wet). Those figures are the render, not a comparison.

### The Redux recording needed

Scheduled by the orchestrator, not run by a lane. Input script: the `$P` presses of `docs/pc-port.md`, "Game-over jingle".

1. **Register values** (cheap, decides the [A] items). **Recorded (R1), above.** Extend `redux/libsnd_probe.lua`'s passive SPU Write breakpoint with one
   line per store that changes the value, for `1F801D84/86` (`vLOUT/vROUT`), `D98/9A` (EON), `DA2` (mBASE), `DAA` (SPUCNT bit
   7) and `DC0..DFE`. Command: `.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 --out
   build/pc/libsnd-reverb` (the tool the game-over capture was made with; these presses and `--until-pass` are the PC path's, to be
   checked against the Redux route). Runtime not measured; the `--timeout` is a bound. It answers the type-to-preset mapping, which of `SsSetRVol`/`SsUtSetReverbDepth` programs the output and at what
   scale, and the EON mask per voice during the jingle.
2. **Work-area contents** (decides the core itself). **Recorded (R3) and compared (S20), above.** SPU RAM decoded transiently from Redux save states, as the bank study did
   (`docs/sound-d9-study.md`, "Bank RAM and SPU RAM"), at a few vblanks inside the jingle, against `pc_game`'s work area at the
   same vblanks; written under `build/` only. Compare 7E0C0h..7FFFEh modulo the buffer rotation.
3. **Wet audio** (the pass criterion). **Recorded with patch 0004 (R4 tap above); global comparison FAIL.**
   R4a supplies the S20 reference, R4b (50 s) and R4c (90 s) the later S22/S23 references. Monitoring remains
   a separate listening check. RMS per 100 ms window must be within 1 dB over the jingle and tail, and the
   long-term spectrum within 3 dB per third-octave band from 100 Hz to 10 kHz.
   **Those tolerances are ruled (user, 2026-11-10): they are S20's pass line.**


### 234.3 R: bounded per-note dry diagnostic (m7-r4dry1-r1)

The addendum limits the dry work to native **234.300–234.400 s R**, Redux
**11.470–11.570 s R**, at the existing global anchor native 228.000 = Redux 5.170.
Investigation stopped after the cause class was identified (03:13–03:17 PST, 2026-11-11,
within 45 minutes). No independent local lag, phase or gain was fitted. No production
native code changed; R4a remains **FAIL 122/167**, both spectra 21/21.

Optional `--voices` / `--spu-voices` diagnostics record 24 × (envelope, interpolated raw,
dry L, dry R) s32 little-endian per sample, plus KON/KOFF sample indices. The scratch native
mixer and patch 0004 only observe the existing synthesis arithmetic. Voice dry sums exactly
reconstruct both component channels in the chosen window. All 38 jingle key identities pair
with zero missing/extra; native and Redux WAVs and component sidecars are byte-identical to
the preceding R4a capture (hashes in the component section above). This links the new records
to the existing failure rather than to a changed render.

Five notes contribute to the right-channel dry output. All five have envelope **32767 on
every one of the 4,410 samples on both sides** (maximum envelope difference 0). Neither trace
has a KOFF since these current KONs through the end of the window. The previous KON on each
physical voice is listed explicitly: prior reuse exists, but no note replacement occurs during
this window. Identity includes start address, pitch, both ADSRs and L/R volumes, not just voice.
All five use ADSR1=45055, ADSR2=24526, L volume=0; voice 3 uses R volume=2497, the others 1519.

| Native/Redux voice | Start / pitch | Current KON N/R samples | Previous KON N/R samples | Raw correlation at global anchor | Dry R RMS N/R dBFS |
|---|---|---|---|---:|---|
| 3/3 | 286192 / 2048 | 10061998 / 235205 | before native tap / 159499 | +0.976136 | −25.190 / −25.190 |
| 8/8 | 306240 / 4096 | 10188418 / 361607 | 10112713 / 285900 | +0.981909 | −28.554 / −28.556 |
| 5/5 | 389936 / 6137 | 10264123 / 437288 | 10262653 / 435819 | −0.503969 | −32.681 / −32.695 |
| 10/10 | 306240 / 6137 | 10264123 / 437288 | 10188418 / 361607 | +0.552576 | −29.462 / −29.467 |
| 14/14 | 342256 / 6137 | 10264123 / 437288 | 10150198 / 323392 | −0.197771 | −33.145 / −33.163 |

Individual dry RMS deltas are at most 0.018 dB; raw RMS deltas at most 0.02 dB. The
**summed dry** R RMS is −21.570451 native versus −20.801952 Redux (−0.768499 dB).
For dry samples before main gain, the mean-square identity is
`E[(sum voices)^2] = sum E[voice^2] + 2 sum E[voice_i * voice_j]`:

| Mean-square term (sample units squared) | Native | Redux |
|---|---:|---:|
| Sum of individual voice energies | 7063095.014739 | 7056814.609297 |
| Intervoice cross term | 416098.301134 | 1870167.315646 |
| Summed dry energy | 7479193.315873 | 8926981.924943 |
| Dry/wet cross term | −4089676.733787 | 301393.540136 |

The intervoice cross difference is **100.4%** of the summed-dry energy difference; the
slightly larger native individual energy offsets 0.4%. The review correction (`m7-r4wet1-r1`)
identifies **relative key-on timing (class a)**: measured KON offsets are −10 samples for v3,
+8 for v8 and +32 for v5/v10/v14, a **42-sample spread between notes**. Summing each Redux
dry R trace at `rsample - delta`, with no search or fit, gives the second diagnostic line
**"KON-aligned (measured offsets, no fit)"**: −21.649286 dBFS, mean-square 7344652.640136,
native minus Redux **+0.078835 dB**, within 0.1 dB. Per-note raw correlations after those
measured offsets are v3 +0.999270, v8 +0.981876, v5 +0.265214, v10 +0.963614,
v14 +0.350384. The remaining low v5/v14 correlations may involve interpolation/decoder
history; they do not overturn the summed-energy result.

`r4_dry.py` now rejects a selected-note filter that omits any voice with non-zero dry R,
even if omitted voices cancel. The existing records pass that check on both sides. The
much more negative native dry/wet cross term explains why separate component RMS cannot
predict the mixed delta (−1.36 dB); wet-swap remains −1.08 dB and dry-swap −0.13 dB.
Next attribute the 42-sample relative KON spread to **Redux batch granularity versus native
scheduling (S18 rule T)** before changing scheduling. This establishes the timing cause of
the dry-energy difference, without establishing which implementation has a defect.

New ignored sidecar SHA-256:

| File | SHA-256 |
|---|---|
| `build/pc/r4dry1/native.voices` | `cf00d00a5b4e2db662e43bd7b4f7ff59814b73bb331a9075dff139d8fc65d3ed` |
| `build/pc/r4dry1/redux.voices` | `dbf113ad9554ed1dcc8ec8e283f6218d5d7859a789e984dec96741faaec3dfec` |

Patched Redux expected/actual source trees both equal
`748943608efd1de7a13b0c1568aa150bb5bfd867`. Build under the same cap as r4tap1
(`ulimit -v 4194304; REDUX_NO_CGROUP=1 JOBS=8 nice -n 19 make redux`). After the current native
build, prepared jingle state and `$P` press script above:

```sh
.venv/bin/python tools/pc/native_sound_probe.py --out build/pc/r4dry1/pc_game_probe --parts build/pc/r4dry1/native.parts --voices build/pc/r4dry1/native.voices --start 10010700 --end 10539900
.venv/bin/python tools/pc/game_run.py --program build/pc/r4dry1/pc_game_probe --frames 7600 --timeout 1500 --log build/pc/r4dry1/native.log $P --trace-state -- --trace-sound --audio-wav build/pc/r4dry1/native.wav
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --spu-wav build/pc/r4dry1/redux.wav --spu-parts build/pc/r4dry1/redux.parts --spu-voices build/pc/r4dry1/redux.voices --log build/pc/r4dry1/redux.log
.venv/bin/python tools/pc/r4_dry.py --native-voices build/pc/r4dry1/native.voices --redux-voices build/pc/r4dry1/redux.voices --native-parts build/pc/r4dry1/native.parts --redux-parts build/pc/r4dry1/redux.parts --native-log build/pc/r4dry1/native.log --redux-log build/pc/r4dry1/redux.log
```

### R4a wet input and history (m7-r4wet1-r1)

**R4a remains FAIL: 122/167 RMS channel-windows, 33 quiet, 21/21 spectrum bands per channel.**
No production source or DSP change. The two r4dry1 review fixes above precede this work in
separate commits. The fixed anchor remains native 228.000 = Redux 5.170; no phase search,
per-window alignment or gain fit is used in these wet experiments.

The extended observation-only taps record the EON register mask and exact sum of selected
post-volume voice products. Native also records that sum immediately before its input clamp
and the actual wet output. The reference input below is this measured EON sum, fed through
the native signed-16 input clamp; Redux's internal input resampler is not observed. At
235.3–235.5 and 236.1–236.5 both masks are **0x007fff** (voices 0–14); reference SPUCNT is
0xc081, mBASE 0xfc18, vLOUT/vROUT 0x4080 throughout those windows. This is not an omitted
EON voice in the current window. Physical voice masks elsewhere can differ with allocation;
note identity, not physical voice number, remains the pairing rule.

Native `--wet` writes five s32LE per frame: mask, unclipped input L/R, wet output L/R.
Its `.state` records precede each global 100 ms sample: u64 sample, u32 native structure size,
the native state object and all 512 KiB sound RAM. These are host-ABI scratch records.
Redux `--spu-wet` writes six u32LE registers per frame (EON low/high, SPUCNT, mBASE,
vLOUT/vROUT), plus `.state` records of u32 sample and the 8000-byte physical work area
7e0c0..80000. Redux checkpoints are sample 0 and samples congruent to 3087 mod 4410,
which coincide with the declared global anchor. The patch does not read, replace or change
the reference DSP algorithm. Native and Redux WAV/parts/voice files are byte-identical to
r4dry1; a Redux repeat also has identical new register/history bytes.

`r4_wet.py` reconstructs all **529,200** native EON sums exactly from the voice rows and
masks, then replays the unchanged native DSP from the 227.0 s state. Native input plus saved
state reproduces **all 529,200 stereo wet frames exactly**. Local saved-state replays also
equal the continuous replay. This verifies the diagnostic, not the DSP against hardware.
The tool writes the exact inputs and replay outputs plus `history-vectors.json`: all 120
native state vectors, native FIR in/out arrays and cursor/phase, and both physical work-area
hashes/first 16 words. Reference cursor/FIR histories are not captured, so raw physical RAM
differences are not treated as equivalent logical-state comparisons.

At K9 (native KON **10150198**, reference KON **323392**) the existing group-9 ENVX
ruling stands: retain the native/psx-spx ended-voice behaviour; do not change allocation to
imitate Redux's retained envelope. For example, the fixed-anchor samples immediately around
that KON have the following unclipped EON sums; reference samples are the global counterparts,
not a local KON alignment:

| Native / Redux sample | Native input L/R | Redux input L/R | EON both |
|---|---|---|---|
| 10150196 / 323393 | −678 / 2335 | −2309 / 3399 | 0x7fff |
| 10150197 / 323394 | 71 / 2373 | −1600 / 4068 | 0x7fff |
| 10150198 / 323395 | 703 / 2509 | −967 / 4041 | 0x7fff |
| 10150199 / 323396 | 1175 / 3138 | −789 / 3370 | 0x7fff |
| 10150200 / 323397 | 1466 / 4139 | −987 / 2693 | 0x7fff |

**Input versus history controls.** All wet levels below include the native main gain;
reference wet uses the reference gain. "Reference input" runs from 227 s with saved native
state and unchanged native operations, substituting only the fixed-anchor reference EON sum.
This changes 20 original failing mix windows to passing, but introduces 18 failures: **124/167**
on the original 167 active windows, with 33 original quiet windows excluded. It is a
counterfactual sensitivity result, not a new R4a verdict. Clearing native work RAM and both
FIR histories at 227 s gives the same counts; its target-window outputs around K9 and
235.3–236.5 are **bit-identical** to saved-initial-history outputs. Earlier native history
therefore does not explain these target failures in this replay.

| Native window / ch | EON input N/R dBFS; correlation | Actual wet N/R dBFS | Native wet with reference input dBFS | Mix delta actual / reference-input dB |
|---|---|---|---:|---|
| 230.1 L (contains K9) | −23.031/−23.100; +0.670706 | −18.283/−20.521 | −18.159 | +1.731/+1.804 |
| 235.3 L | −22.415/−22.676; +0.824491 | −20.376/−24.417 | −20.362 | +3.692/+3.032 |
| 235.4 L | −25.729/−25.853; +0.758728 | −21.431/−25.783 | −21.799 | +3.508/+3.032 |
| 235.5 L | −28.788/−29.030; +0.699776 | −23.284/−26.379 | −23.873 | +2.068/+1.215 |
| 236.1 R | zero/zero | −40.292/−42.902 | −41.634 | +2.615/+1.270 |
| 236.2 R | zero/zero | −46.264/−48.947 | −47.461 | +2.691/+1.490 |
| 236.3 R | zero/zero | −52.173/−54.692 | −53.323 | +2.533/+1.375 |
| 236.4 R | zero/zero | −58.108/−60.896 | −59.184 | +1.811/+0.725 |

Mix deltas apply the −60 dB floor to both levels as in the swap diagnostic. The last row
still fails: reference mixed RMS is below the floor while the substituted output is above
it. All four original pure-wet R windows therefore remain failing. Prior input differences
account for roughly 1.1–1.3 dB of their wet-level difference, leaving 1.27–1.71 dB in the
wet component. The three named L windows also remain failing.

To distinguish **current** input from already accumulated history, restart each window
from its own saved native state and run only its 4410 samples. At 235.3/235.4/235.5 L,
replacing only that window's input yields wet −20.485/−21.304/−23.401 dBFS, compared
with original −20.376/−21.431/−23.284. With that window's input zero but saved history,
wet is −21.641/−22.202/−23.603 dBFS; with its history zero and native input retained,
wet is −28.224/−30.767/−34.053 dBFS. These are separate nonlinear/quantized controls,
not additive energies. They locate substantial accumulated wet history before each window.
For 236.1–236.5 both captured EON inputs are exactly zero: saved history plus zero input
reproduces the original wet exactly, while clearing local history gives exactly zero output.
The late tail is wholly history-driven at that point, not a newly routed input.

**Cause class and next step.** The dry exception is relative KON timing. The wet failures
contain input-history sensitivity, with a residual in state evolution/operations after
reference-input substitution through the native DSP. Current input level, missing EON routing
and pre-227 native history do not explain the named residuals. This does **not** establish a
native arithmetic defect: reference FIR/cursor state and its internal resampling input are
not known, and the two engines have not run with identical complete state. Next obtain an
observation-only reference impulse/step trace with declared zero work/FIR history, sample
phase and cursor, and compare the native response using that same input; locate the first
divergent stage against psx-spx before any DSP correction. Keep R3's cell-level agreement
separate from full-path equivalence. Retain **reverb unverified** and S18 rule T.

Reproduce after `make pc`, the prepared jingle state and the same `$P` route above:

```sh
ulimit -v 4194304
REDUX_NO_CGROUP=1 JOBS=8 nice -n 19 make redux
.venv/bin/python tools/pc/native_sound_probe.py --out build/pc/r4wet1/pc_game_probe --parts build/pc/r4wet1/native.parts --voices build/pc/r4wet1/native.voices --wet build/pc/r4wet1/native.wet --start 10010700 --end 10539900
.venv/bin/python tools/pc/game_run.py --program build/pc/r4wet1/pc_game_probe --frames 7600 --timeout 1500 --log build/pc/r4wet1/native.log $P --trace-state -- --trace-sound --audio-wav build/pc/r4wet1/native.wav
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --spu-wav build/pc/r4wet1/redux.wav --spu-parts build/pc/r4wet1/redux.parts --spu-voices build/pc/r4wet1/redux.voices --spu-wet build/pc/r4wet1/redux.wet --log build/pc/r4wet1/redux.log
.venv/bin/python tools/pc/r4_wet.py build/pc/r4wet1
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4wet1/redux.wav --native build/pc/r4wet1/native.wav --start 228 --end 238
```

The cap applies to the Redux build shell; use a fresh shell for the native capture. Patched
Redux expected/actual source trees both equal `2690b54db11a8eeb0f3fb6596f327ed7e776a306`.
Ignored evidence is under `build/pc/r4wet1/` (`wet-analysis.log`, `r4a.log`, capture logs).
Existing WAV/parts/voice hashes are unchanged; new SHA-256 values:

| File | SHA-256 |
|---|---|
| native.wet | `8bd2945000006e23b8950f53625f7217b6942c821bdfc4eddf02c5d372cc10de` |
| native.wet.state | `e4f9863f550486841f9c10bf38d2d7ad9117ab1f650e8c20cd3e018853e23fce` |
| redux.wet | `393e17c20ed3d3945f9cfe8c0b67c7948a73d926c3c89a8a36846856322fdddd` |
| redux.wet.state | `7cd8641b72038c72d9fe50288bb139ba49eeea1dee4dc7c8be6f796b1e288aa6` |
| native.input | `7fead25229c5ff6df1eb1983d2e1c44a81573eca597417f27d4c1d4dfe7fa080` |
| redux.input | `5854a41f9ddfc3647555fcfa65452651dfba544fa1b9cd85a49dc1d4a5920bce` |
| history-vectors.json | `235b106c138230598d1e79cca672af5f188c2641e401d29a015712ceb885249c` |

### R4a reference trace and the reverb send (m7-r4ref1 r1)

**The first divergent stage is the reverb send (the input), not the DSP.** Redux's voice key-on start latches the voice's
reverb flag (`EON` bit and SPUCNT bit 7) and the voice feeds the unit only while that latch holds, until its next key-on;
the native mixer reads the live EON register every frame. psx-spx gives EON only as "Destination (0=To Mixer, 1=To Mixer
and to Reverb)" and says nothing about a latch, so both are [A]; this is a Redux-side behaviour against the native
reading, not a native bug against psx-spx text. No DSP or production source changed. R4a stays **FAIL** and **reverb
unverified**.

**1. Declared-start reference, both DSP sources (a DSP-source replay, not an emulator trace).** This is not the
observation-only impulse and step run in the emulator that the m7-r4ref1 brief asked for: no Redux process ran. Two scratch
harnesses (never committed, and **not retained**: deleted with the task's scratch, so the per-stage traces below cannot be
re-inspected; only the table survives) compile the two DSP sources outside any emulator: one Redux's own
`src/spu/reverb.cc` from the local Redux tree with a scratch declaration header, the other `src/pc/spu/reverb.c`. It
therefore covers the two reverb units' arithmetic only, not Redux's SPU around them (its key-on, EON and mixer handling,
which section 2's capture covers), and no comb sums were recorded as a stage of their own (they enter only through the
22,050 Hz output). The emulator-side observation is m7-reverbpar1's (lane6), not this section's. Setting:
the game's R4a setting (Studio Small, mBASE 0xFC18, vLOUT/vROUT 0x4080, SPUCNT bit 7), zero work area, zero FIR histories,
the buffer address at mBASE, the first frame a left one. Per frame both record the decimated input, the SAME, DIFF, APF1 and
APF2 cells written, the 22,050 Hz output after the output volume and the 44,100 Hz output pair. 20,000 frames each:

| Input | First divergent stage |
|---|---|
| impulse 0x4000 on L at frame 0 (left phase) | none: every stage equal in all 20,000 frames |
| impulse 0x4000 on L at frame 1 (right phase) | none |
| impulse 0x4000 on R at frame 0 | none |
| step 0x1000 on both from frame 0 | none |
| uniform noise ±8,000 on both | none |
| uniform noise ±60,000 (beyond 16 bits) | the input resample, frame 1: native −1, Redux −2. Native clips each 44,100 Hz input to 16 bits before the FIR; Redux keeps the full sum through the FIR and clips after it. psx-spx gives the coefficients only, so this is [A] on both sides; the R4a input never reaches it (the exact replay below clips once and still matches) |

**2. Redux's own capture, replayed.** `tools/pc/r4_send.py build/pc/r4ref1` (the r4wet1 Redux capture copied there) builds the
reverb input from Redux's per-voice post-volume products two ways and replays each through **the native DSP** from Redux's
declared start (checkpoint 0's work area at mBASE, the buffer address at mBASE, zero FIR history, left first):

| Send model | Native DSP against Redux's recorded wet |
|---|---|
| latched at each voice's key-on (Redux) | **881,871/881,871 frames exact**; the final mix rebuilt from the parts = `redux.wav` exact |
| live EON register (native, the r4wet1 "reference input") | 519,705 frames differ, from frame 27,651 |

**The first divergence, at the send (reconstructed from the capture, m7-r4ref1fix r1).** The first frame whose clipped
send sum differs between the two models is capture frame **27,253**: live/native **[102, 167]**, latched/Redux **[99, 164]**
(L, R), EON **0x6bc6** at that frame and the one before. The one differing audible voice is **voice 2** (product [3, 3]):
its last key-on is at sample 27,218 with EON bit 2 clear; the game sets EON bit 2 at frame 27,219, one frame after that
key-on, so the latched model holds 0 and the live model sends; 27,253 is voice 2's first audible frame since the key-on.
Both values are models built from Redux's recorded per-voice products (`redux.voices`), the EON tap (`redux.wet`) and the
key-on lines (`redux.log`) with `r4_send.py`'s `keys`, `masks` and `send`; they are not a send Redux printed. 369,866 frames
differ in the send sum in all. The wet output parts later (frame 27,651, below) because the send reaches the output only
through the reverb's delay lines. psx-spx's
[EON register](https://psx-spx.consoledev.net/soundprocessingunitspu/#0x1f801d98-eon0-voice-015-echoreverb-enable)
defines the routing only and gives no key-on latch, so which value the hardware sends at 27,253 stays open (the user
question below).

The two models differ in 538,329 audible voice-frames on voices 0, 2, 3, 4, 8 and 10: 529,625 send only under the live model
(the game sets the voice's EON bit after its key-on was processed, so Redux's latch holds 0), 8,704 only under the latched
model. The harness on the Redux source gives the same exact replay, so the native and Redux DSPs agree bit for bit on the
whole real input under the latched send. The r4wet1 residual (1.27–1.71 dB of wet after substituting the "reference input")
is this send difference: that input was the live model, which Redux never ran.

**3. R4a against a live-send reference.** `r4_send.py` writes `build/pc/r4ref1/redux-live.wav`: Redux's recorded dry, CD and
main gain, with the wet replaced by the live-send replay (native DSP). `wet_compare.py --redux build/pc/r4ref1/redux.wav
--native build/pc/r4ref1/native.wav --start 228 --end 238` (the r4wet1 files, hashes below):

| Reference | RMS windows within ±1 dB | range, mean | quiet | bands L / R |
|---|---|---|---|---|
| `redux.wav` (as recorded, latched send) | **122/167** | −1.64..+3.69, +0.40 dB; 1 native-above-floor failure | 33 | 21/21, 21/21 |
| `redux-live.wav` (live send) | **153/167** | −1.33..+1.74, +0.17 dB | 33 | 21/21, 21/21 |

The windows r4wet1 named, wet only (dBFS, after the main gain):

| Window | Native wet | Redux recorded (latched) | Redux, live send |
|---|---|---|---|
| 230.1 L | −18.284 | −20.522 | −18.159 |
| 235.3 L | −20.376 | −24.418 | −20.362 |
| 235.4 L | −21.432 | −25.784 | −21.800 |
| 235.5 L | −23.285 | −26.380 | −23.874 |
| 236.1 R | −40.303 | −42.918 | −41.649 |
| 236.4 R | −58.189 | −61.004 | −59.278 |

The remaining 14 windows were not attributed in this task. The about 1.1–1.3 dB still left in the tail windows is the
input difference r4wet1 measured (which notes sound, and when), not the DSP.

**A second, smaller [A] difference: APF intermediates.** On the louder live send the two DSPs part in 190 frames (Redux
frames 316,598..321,798, at most 117 LSB in the final mix). The first divergent stage is APF2's write at frame 316,592
(left): APF1's write saturated to −32,768 on both; native then forms APF1's output from the unsaturated value
(`Lout = Lout*vAPF1 + [mLAPF1-dAPF1]` with the pre-store Lout), Redux from the saturated one, so the APF2 write is native
2,783, Redux 3,157. psx-spx: "The values written to memory are saturated to -8000h..+7FFFh", nothing about intermediates
(this doc's rule "Intermediate sums ... are not saturated" is [A]). Both DSP variants give 153/167 on the live-send reference.

**Acceptance criterion (asked by m7-r4ref1; ruled 2026-11-27, below).** (1) The DSP counts as verified against Redux by the
declared-start trace (every stage equal for impulse, step and in-range noise) and by the exact replay of Redux's whole
capture (881,871/881,871 wet frames under Redux's send). (2) R4a is judged against the reference whose send matches the
native reading the user picks: **keep the live EON send** (psx-spx's register, no latch) and judge against `redux-live.wav`
(now 153/167, still FAIL by the ruled ±1 dB rule; the 14 windows to be attributed next), or **adopt Redux's key-on latch**
as an [R] rule in the native mixer and judge against `redux.wav`. The two [A] overflow points (input clip before or after
the FIR; APF intermediates saturated or not) need a ruling only if hardware evidence appears; neither moves R4a's count.

**Ruled (user 2026-11-27 ~08:35, accepting the orchestrator's recommendation: "Go with your recommendations on the
questions").** (1) The reverb send follows **Redux's key-on latch**: a voice's reverb flag (EON bit, and SPUCNT bit 7 as Redux
latches it) is taken at that voice's key-on and held until its next key-on; an **[R]** rule (Redux-attested; psx-spx's EON
text gives routing only and is silent on timing). R4a is judged against `redux.wav` as recorded. (2) **No** intermediate
saturation: native keeps psx-spx's memory-only saturation (reflection pre-IIR, comb, APF prewrite and post-add stay
unclipped); recorded, nothing changed. Implemented and measured by m7-r4latch1 ("The reverb send: key-on latch").

Ignored evidence under `build/pc/r4ref1/` (Redux files copied from `build/pc/r4wet1/`, unchanged):

| File | SHA-256 |
|---|---|
| native.wav | `4c92f81234db02363ab1ff2ace6f60ec239632d242b7785c4fe5e08e475229cc` |
| redux.wav | `8101c0a634d01a5efb7441b73d4f729701f023e3cfb7eec3730260d7eb61a973` |
| redux-live.wav | `f7b82fe4a1aeeace23c11305f7835e24ddefe003c66ef2d6fabf67ebeff8e834` |
| redux.log | `8b2fea67d47c29c519a6e7b9aa37b5aece7cad3dd34c212a896019bcfcab1cc8` |
| redux.wet | `393e17c20ed3d3945f9cfe8c0b67c7948a73d926c3c89a8a36846856322fdddd` |
| redux.voices | `dbf113ad9554ed1dcc8ec8e283f6218d5d7859a789e984dec96741faaec3dfec` |

### The reverb send: key-on latch (m7-r4latch1 r1)

**The rule as implemented ([R], user ruling 2026-11-27).** `pc_spu_key_on` marks each keyed voice; the mixer's next frame
(`render_frame`, first statement: `pc_spu_voice_latch_sends`) sets the voice's send to *EON bit set and SPUCNT bit 7 set*, as the
registers hold them at that frame, and the voice feeds the unit while that latch holds, until its next key on. So an EON or
SPUCNT store between the key on and the voice's first frame (the sequencer tick's own EON write, which follows its key write:
`libsnd_seq.c` `seq_key_flush`, rule T) counts; a store after it, a key off, or `pc_spu_reverb_voice` changes nothing until
the next key on. A reset clears every latch. This is r4ref1's measured rule, "the EON bit at the voice's own key-on sample",
with native's key-on sample being the voice's first rendered frame: native has no CPU time between two stores of one tick.

**Checks.** `pc_sputest` `test_reverb_send_latch` (EON set after the key on's frame: no send until the next key on, checked
against the dry render; EON cleared after it: keeps sending, equal to the always-on render; a key off keeps the latch; SPUCNT bit
7 clear at the key on: no send; the same-tick key on then EON store: sends): 8,265 checks PASS; with the mixer put back to
the live EON read, 7 of them fail. `tools/pc/r4_send.py build/pc/r4ref1` replays Redux's capture through the **production
mixer path** (m7-r4latch1fix): `pc_spu_render` itself, one frame at a time, with Redux's per-voice post-volume products injected
in place of the voices' own (`pc_spu_mix_inject`, a PC-only hook in `mix.c`, off unless a replay sets it) and Redux's tapped
EON and key-ons stored per frame, so `render_frame`'s own latch call, voice selection, reverb-input sum and clip and
`pc_spu_reverb_frame` are the code the game runs: **881,871/881,871 wet frames = Redux recorded**. Mutant: with the mixer's
`eon` initializer put back to the live read (`pc_spu_reverb_get().on_mask`, BASE's line) the same replay gives 362,166/881,871
(first miss frame 27,651, wet `[176, -123]` against `[177, -123]`) and exits 1; restored, 881,871/881,871 again. Retained in
`build/pc/r4latch1fix/` (`replay-tip.txt`, `replay-mutant.txt`, `mutant.diff`). Control, not the pass (m7-r4latch1): the latch
called directly (`pc_spu_voice_latch_sends`) gives 881,871/881,871 masks = the latched model, and those masks summed in Python
(`send()`) through `pc_spu_reverb_frame` 881,871/881,871 wet frames; both stay exact under the mutant, as they bypass
`render_frame`.

**Historical state-load R4a comparison: FAIL.** Fresh `build/pc/s20-reverb.wav` (the command in "Work area: native
against R3", SHA-256 prefix `c26a146586a881078ee34a87`), against `build/pc/r4ref1/redux.wav` (`8101c0a6…`).
The [cadence comparison](#s20-reference-cadence-m7-s20scale1) records the S20 measurements accepted under R-Q6.

| Run | 228.0–238.0 s (former S20 window) | 222.7–232.7 s (retimed diagnostic) | R3 area level, offset 1,528 |
|---|---|---|---|
| live EON read (BASE behaviour, same tip otherwise) | 15/122, bands 20/21 L, 20/21 R | 122/167 | −0.40 dB |
| **latched at the key on's first frame (committed)** | **15/122**, 78 quiet, 24 native-above-floor fails; bands 20/21, 20/21 | **122/167**, 33 quiet; 21/21, 21/21 | −0.40 dB |
| latched at the KON store, before the tick's EON store (first try, replaced) | 10/122 | 78/166 | −4.70 dB |

The committed latch's WAV is byte-identical to the live read's over the whole 7,600-pass route: in this route no voice's
EON bit changes between its first frame and its next key on, so the latch changes nothing audible here (as m7-reverbpar1's
"first native render" control predicted). The fixed 228–238 s window no longer holds the phrase: the route's jingle now
starts at vblank 13,371 (first key on; `SsSepOpen` 13,361), 308 vblanks before the old 13,679, so the alignment finds
correlation 0.895 only (reverbpar1 found the same).

**Historical comparison at the KON store (corrected by m7-r4hist1 below).** The six differences counted in this paragraph
compare Redux's first-sample send with native's pre-EON KON-store value, not native's committed first-frame latch. In particular,
voice 6's native bit becomes 1 before rendering; the history discrepancy does not produce a first-sample mismatch there.
The first failing retimed window is native **223.1 s R** (Redux 5.57 s): −1.60 dB (native
−17.10, Redux −15.50 dBFS), then 223.2–223.6 R. Its cause is the send of the jingle's opening notes. Of the 44 jingle key-ons
(all matched to native by start, pitch and voice, within −10..+333 samples), 6 latch differently: Redux sends, native not, at
Redux samples **235,205 (voices 3 and 4)**, 238,865 (voice 5) and 322,645 (voice 12): there Redux's EON store for the voice
lands *in the key-on's own sample* (EON changes at 235,205 itself, 0x6AC7 → 0x6ADF), so its latch takes the new bit; and two
whose EON register already differed before the key on (voice 6 at 242,554: Redux 1, native 0; voice 8 at 285,900: Redux 0,
native 1). In Redux the same store also lands *one sample after* the key on (voices 0–2 at 234,458: EON changes at 234,459, so
the latch holds 0): of the jingle key-ons whose own bit changes, 4 change in the key-on sample and 4 one sample later. Whether
Redux's sample boundary falls between the tick's KON and EON stores is its CPU timing, which native does not model; neither
latch point reproduces both. The KON-store latch reproduces the "one sample later" cases and loses the opening chord
(78/166). The first-frame latch reproduces the "same sample" cases and is the live read here (122/167).

**R3 work area at the tip (item 5).** Snapshots moved with the jingle (`--spu-snaps 13342-13692`, 29 vblanks before the first
key on as before; offset 1,528 = Redux's first key on 14,899 − 13,371): the newest 3 steps stay bit-identical: APF cells
**3,852/3,852** exact and SAME/DIFF pairs **1,926/1,926** under the [R] rounding (R3 itself 648/648, 324/324); area level −0.40 dB
over 54 pairs. `reverb_area.py` still prints FAIL: one located snapshot in the quiet area before the first key on
(320/321 agree with `pc_game`'s address) and one ambiguous one (29/30 recorded position among the fits). The live read gives
the same two misses (314/315, 35/36 on 13330–13680), so they come from the route's quiet lead-in, not from the latch.

Ignored evidence: `build/pc/r4latch1/` (native sound probe at the tip: `native.parts`, `native.voices`, `native.wet`,
`native.log`; `live.wav`, `b.wav` the two controls), `build/pc/reverb-native*/`.

### Zero-history stage boundary (m7-reverbpar1-r1)

This completes r4wet1's named next diagnostic. It is a comparison of an isolated, unchanged Redux reverb unit with native from a common declared state, rather than two game states assumed equivalent. No Redux DSP implementation or disassembly was read, copied, or changed. Debug symbol layouts, function calls, RAM and FIR values are black-box observations; arithmetic below is independently derived from [psx-spx, SPU Reverb Formula / Reverb Buffer Resampling](https://psx-spx.consoledev.net/soundprocessingunitspu/), the project's independent public-formula reader, and the already recorded R3 rounding. Redux intermediate arithmetic remains a hypothesis fitted to its observed writes and outputs.

`tools/pc/reverb_parity.py` uses the existing observation patch 0004 and `redux/r4_play.lua`. At the first `captureWet` boundary it saves the shared input/output FIR arrays, alternating phase and call counter, zeros and verifies them, and calls the reference's existing left/right methods on a separate zeroed unit and 512 KiB RAM. After the probe it restores all six shared objects byte for byte and verifies all 524288 bytes of live SPU RAM are unchanged. Normal 1200-vsync Dynarec Lua playback then completes and validates the WAV tap. Each successful run's playback WAV has the canonical R4a hash `8101c0a634d01a5efb7441b73d4f729701f023e3cfb7eec3730260d7eb61a973`; the probe does not change the normal recording.

Declared configuration: Studio Small/type 2's 32 public preset registers, 8000-byte work area at physical `0x7e0c0`, initial cursor at that base (halfword `0x3f060`), EON 1, SPUCNT reverb enable, output gains `0x4080/0x4080`, first frame left. All 4000 work halfwords and both channels' 39 input and output FIR slots are zero. Native resets/configures its own unit identically. Its entire wet stream must match the existing `r4_wet.py` replay from the emitted zero state and exact same input.

Every frame records cursor in halfwords, wet L/R and all 4000 work-area halfwords. A sidecar records 39 input samples/channel, 20 nonzero output-history samples/channel, phase and counter, newest first. The inactive channel's oldest output sample is age 39 and cannot enter a 39-tap convolution; that one unused slot is normalized to zero. No meaningful sample is omitted. The complete FIR/phase sidecars agree until the boundaries below, so an earlier resampler state mismatch is excluded within these runs.

Reproduction (reference/state/BIOS are existing ignored local inputs; never commit the generated traces, WAVs or state):

```sh
.venv/bin/python tools/pc/reverb_parity.py \
  --redux /home/chris/MML1-lane3/bin/pcsx-redux/pcsx-redux \
  --state /home/chris/MML1-lane3/build/pc/r4-state/pre-jingle.state \
  --bios /home/chris/MML1-lane3/bin/pcsx-redux/Scph7001.bin \
  --scratch /home/chris/.cache/mml-tmp/reverbpar1 \
  --out build/pc/reverbpar1/NEW-impulse --stimulus impulse
# Repeat with a new output directory and --stimulus step.
# First capture the ACTUAL reference input at the existing entry boundary:
.venv/bin/python tools/pc/reverb_input.py \
  --redux /home/chris/MML1-lane3/bin/pcsx-redux/pcsx-redux \
  --state /home/chris/MML1-lane3/build/pc/r4-state/pre-jingle.state \
  --bios /home/chris/MML1-lane3/bin/pcsx-redux/Scph7001.bin \
  --scratch /home/chris/.cache/mml-tmp/reverbpar1 \
  --out build/pc/reverbpar1/NEW-direct-input
# Repeat reverb_parity with a new output directory and replace --stimulus with
# --input build/pc/reverbpar1/NEW-direct-input/input
# Add --seed build/pc/reverbpar1/NEW-direct-input to replay the common live state.
# Earlier reconstructed input (a separate diagnostic, not the actual mix):
# --input /home/chris/MML1-lane3/build/pc/r4wet1/redux.input
```

Reference executable SHA256: `56d7ebce0dd0cc932ae9abf5bf36f7bc587589bdcfdb810818dd738908690f74` (existing patched build; pinned base and observation-patch provenance in r4wet1 above). The probe is specific to its x86-64 ABI and debug layout; it checks the unit/array sizes and rejects failures. A valid diagnostic exits 0 even when its traces differ; this is not an S20 acceptance exit code.

| Input from zero state | First RAM/cursor/wet boundary difference, zero-based frame | First output-FIR difference | First wet difference |
|---|---|---|---|
| Left impulse 16384 at frame 0, then zero; 16384 frames | none; every cell and sample exact | none; phase/counter/input histories exact too | none |
| Left step 16384, R 0; 16384 frames | 10146: DIFF L, cell 3489, native -32768 / Redux -32727 | 10506: newest L -2451 / -2447 | 10522: L -2409 / -2410 (R 655 both) |
| Synthetic left step 8192, R 0; 16384 frames | none | none | none |
| Synthetic left step -16384, R 0; 16384 frames | 10146: DIFF L, cell 3489, native 32767 / Redux 32725 | 10506: newest L 2449 / 2445 | 10520: L 2417 / 2416 (R -661 both) |
| Synthetic right step 16384, L 0; 16384 frames | 10147: DIFF R, cell 2665, native -32768 / Redux -32727 | 10859: newest R -1568 / -1564 | 10871: R -1520 / -1521 (L 532 both) |
| r4wet1 reconstructed reference EON input, 529200 frames at native 227–239 s | 132696 (230.008980 s): APF2 L, cell 2652, native 2047 / Redux 2137 | same frame: newest L -5367 / -5339 | 132706 |

Both reconstructed and directly observed input controls were performed even though the step already diverged. The reconstructed EON sum is a counterfactual stimulus: the actual mix observed below disproves treating it as the reference's live input. Its APF saturation example is therefore not evidence of an arithmetic divergence during the real jingle.

**First step divergence: different-side reflection / IIR.** The common preceding boundary has cursor halfword 259217. Filtered left input is 16383 (public FIR coefficients sum to 32766), and `vLIN=-32768` gives `Lin=-16383`. Both input histories, output histories, phase, cursor and all work cells agree before this frame.

| Stage at step frame 10146 | Native/public-formula calculation | Redux observation or hypothesis |
|---|---|---|
| Same-side reflection / IIR | delay -7107, previous -10832, wall product 5552; IIR write -10832 | observed SAME write -10832 |
| Different-side reflection | opposite delay 21088; `floor(delay * -25600 / 32768)=-16475`; `Lin + wall=-32858` | common source RAM; an extra saturation here would give -32768 |
| IIR | `floor(-32858*28912/32768) + floor(-32417*(32768-28912)/32768) = -32807`; memory saturation gives **-32768** | observed DIFF write **-32727**; saturating -32858 to -32768 before IIR gives exactly -32727 |
| Comb | source cells -10832, -7107, -32487, -32487; sum of scaled products -4284 | same source cells, subsequent APF writes agree |
| APF1 | delay -167, prewrite/write -4176, continuation -2859 | observed write -4176 |
| APF2 / output volume | delay 556, prewrite/write -3201, continuation -1414, volume -713 | observed write -3201, newest output-FIR sample -713 |
| Output interpolation | wet (-270,1669); cursor unchanged on this left frame | exact at this frame; first wet difference 376 frames later |

psx-spx gives `[mLDIFF] = (Lin + [dRDIFF]*vWALL - [mLDIFF-2])*vIIR + [mLDIFF-2]`. Its single-floor reading also gives -32807 here, so the existing R3 rounding choice does not explain this mismatch. Its saturation text is: “The values written to memory are saturated to -8000h..+7FFFh.” There is no intermediate `Lin + wall` saturation in that formula. The first observed differing stage is the DIFF IIR write; pre-IIR clipping is an inference, not a read of Redux's algorithm.

**Reconstructed-input control: all-pass 1 continuation.** At frame 132696, the prior state is common and filtered input is 1181; after vLIN, -1181. SAME and DIFF writes agree (-5785 and -1790). Comb inputs -15317, 8299, -3809, 13658 give -22640. APF1 delay is 15930, APF2 delay -11908.

psx-spx's APF1 sequence is `Lout = Lout - vAPF1*[mLAPF1-dAPF1]; [mLAPF1] = Lout; Lout = Lout*vAPF1 + [mLAPF1-dAPF1]`. Native derives APF1 prewrite **-32907**, stores **-32768** (as does Redux), and continues with the wide -32907, giving APF1 output -5280. APF2 then writes **2047** and the pre-interpolator volume output is **-5367**. Replacing only the APF1 continuation with the saturated -32768 gives -5190, APF2 write **2137**, and volume output **-5339**, exactly the reference observations. The first visible RAM mismatch is APF2, but this controlled calculation locates the candidate cause at APF1's continuation after its memory store. All input FIR samples and phase still agree; output FIR first differs here, wet 10 frames later.

An independent counterfactual using only this project's public-formula reader checks the whole 529200-frame reconstructed stream. Its unchanged form matches every native wet sample. An APF1-only continuation clamp matches every isolated Redux wet and pre-interpolator sample; pre-IIR-only clipping leaves the same 136 wet and 21 pre-interpolator frame differences as the unchanged form. Adding APF2 clipping also fits, so these data do not identify an APF2 deviation. The isolated reconstructed-input native/Redux difference has peak 34 units in 136 left-channel samples, error RMS 0.131039 units and worst active 100 ms isolated-wet RMS difference 0.000022401 dB (230.0 s). The right channel is exact for all 529200 frames. The isolated units are exact in 235.3–235.5 L and the 236 s right tail. Native's zero-state result is also byte-identical to r4wet1's earlier Redux-input/zero-history native replay. Thus these synthetic/reconstructed-input arithmetic differences do not account for R4a acceptance. The directly observed input and live-state control below resolve the earlier uncertainty about common history and call cadence.

**Synthetic APF2 control (not a zero-history acceptance test).** To distinguish APF2 from APF1, a separate private-unit control starts with zero FIR/input, left phase and the same base cursor, but invents three nonzero RAM halfwords at byte offsets from the base: COMB1 +7456 = 32767, APF1 delay +1032 = 32767, APF2 delay +312 = -32768; every other RAM halfword is zero. Frame 0's SAME/DIFF writes are zero. Comb is 20391; APF1 prewrite -728 and continuation 32297 do not overflow. APF2 prewrite is **52457**, storing **32767** in both engines. Continuing with wide 52457 gives -495 and output-volume sample **-250** (native/public reader); continuing with stored 32767 gives -12609 and sample **-6354** (observed Redux). The first output-FIR mismatch is frame 0; RAM agrees and the first wet mismatch is frame 4 (native 0 / Redux 3). Thus APF2 working-value saturation is independently distinguished too. The APF2 sequence in psx-spx has the same memory-store/working-value separation as APF1. This is an invented seeded-RAM diagnostic, not game material or proof that APF2 saturation occurs during R4a. Existing native replay is exact; six shared objects restore exactly, live RAM stays unchanged, and normal playback retains the canonical WAV hash. Raw results and the task-local reproduction script are under `build/pc/reverbpar1/apf2-seeded/` and `build/pc/reverbpar1/apf2_control.py`.

**Further synthetic saturation controls.** The original pre-IIR and APF prewrite hypotheses are incomplete on a longer stimulus. A million-frame stereo stream starts with 131072 frames at +32767 in both channels, then 131072 at -32768, then independent PCG64 seed-20261127 block values (257-frame left blocks, 511-frame right blocks). Its input SHA256 is `f64fc7f7dfdba2f2fdfa1d660122551363b1125ed3fbdfbafe06a95b98ba6f3b`. Zero RAM/FIR and the same cursor/phase are used. The first RAM/FIR difference is frame 532: native APF1 prewrite -35931 stores -32768 in both engines, but wide continuation -23159 versus the fitted -21120 changes APF2; first wet difference is 536. The unchanged public reader matches native completely. Adding only pre-IIR and APF prewrite working-value clamps leaves 754293 differing wet frames; adding comb-sum clipping still leaves 657124. Also clipping each APF's post-add continuation yields **all 1000000 wet samples, newest FIR values, cursors and every work-area RAM cell exact against Redux**. This fits observed behavior; it is not a reading of the reference algorithm.

Three independent invented-RAM controls distinguish those additional boundaries. Each starts at left phase/base cursor with zero FIR/input, uses 128 frames, and assigns only the listed RAM halfwords (byte offsets from the base). All other RAM is zero. The public-formula reader predicts every native write and output at the first boundary before the Redux comparison.

| Synthetic control | Common calculation at frame 0 | Native/public formula | Observed Redux and fitted clamp |
|---|---|---|---|
| Comb sum; seed +7456=32767, +7056=-32768, +4472=32767, +3728=-32768, +1032=32767 | Comb products sum **71142**, APF1 delay product 21119 | APF1 prewrite 50023, saturated memory **32767** | APF1 memory **11648** = 32767-21119, fitting comb clipping before APF1 |
| APF1 post-add continuation; seed +7456=32767, +7056=-15000, +1032=32767, +312=16384 | Comb 28257, APF1 prewrite/memory 7138; post-add continuation **37367** | APF2 memory **27287**, volume **16715** | APF2 memory **22687**, volume **15289**, fitting continuation clipping 37367 to 32767 before APF2 |
| APF2 post-add continuation; seed +7456=32767, +7056=-23000, +1032=16384, +312=32767 | Comb 32452, APF1 continuation 30494, APF2 prewrite/memory 10335; post-add continuation **39125** | Output-volume sample **19715** | Output-volume sample **16511**, fitting 39125 clipped to 32767 before volume |

The comb and APF1-post controls first differ in RAM/FIR/wet at frame 0; APF2-post first differs in FIR at 0 and wet at 4, with no RAM difference at the first boundary. SAME and DIFF writes are zero in all three. The overflowing comb case distinguishes an extra bound before APF1. A cancelling-sum control further seeds +7456=32767, +7056=-32768, +4472=-10000 and +3728=10000, with all other RAM/FIR/input zero. Its four products are 20391, 17184, -5318 and -4927: left-to-right partial sums reach **37575**, then return to **27330**. Both engines write APF1 **27330** and produce volume **5460**; all RAM/FIR/cursor/wet values stay exact for 128 frames. Clipping after each left-to-right accumulation would instead give comb/APF1 **22522**, so that specific partial-clipping model is excluded. Five further controls cover every other pair of positive products, with the remaining two negative: each positive source uses the coefficient's sign at the s16 extreme, and each negative source uses the opposite sign at magnitude 10000. Positive-pair sums span 33328–37814 while the final sum stays in range. All six 128-frame traces agree completely. Thus clipping after every addition in any fixed linear ordering of the four terms is excluded by a control whose first two terms would be its positive pair; this does not prove the actual internal ordering. Reproduction and products: `comb_pair_controls.py`, `comb-pair-controls.json`, and the five `comb-pair-*` evidence directories. Evidence: `comb_cancellation_control.py`, `comb_cancellation_calculation.py` and `comb-cancellation-seeded/{result,stage,calculation}.json`; initial RAM metadata records the invented seed, with the same restoration and canonical playback checks. psx-spx's comb equation sums four scaled delay products, and its APF post-add equations continue into the next stage without a memory assignment at those boundaries. Each extra clamp therefore needs the user's hybrid-rule decision too. All private controls restore six shared objects exactly, leave the live unit/RAM unchanged, reproduce existing native replay and retain canonical normal playback. Evidence: ignored `stress_input.py`, `stereo-stress/`, `stress_hypotheses.py`, `stress-hypotheses.json`, `complete_formula_controls.py`, `complete-formula-controls.json`, and `{comb,apf1-post,apf2-post}-seeded/` with their `*_control.py` drivers. These are synthetic-only controls; none is claimed to occur in R4a.

**Actual input, common live history and cadence.** A read-only breakpoint at the exact entry of the existing `captureWet` tap records `mixStart[0..1]` before each operation, rather than infer it by summing dry voice products selected by the sampled EON register. This observes 529200 consecutive samples, reference 183897–713096 inclusive (4.17–16.17 s). Each prior boundary includes both input/output FIR histories, phase and counter. The initial unit/RAM/FIR seed is saved separately; no shared/emulated DSP state is written by this capture. Normal playback keeps the canonical hash. `tools/pc/reverb_input.py` makes this observation reproducible and rejects partial captures, lost counters, ABI changes and a seed inconsistent with its first FIR record.

The directly observed input SHA256 is `8ce4656d525ff84df2f88bd4823bc107f6371f1fec697ec79918ab506cb09d17`; the earlier reconstructed input is `5854a41f9ddfc3647555fcfa65452651dfba544fa1b9cd85a49dc1d4a5920bce`. They differ in **347764 stereo frames**, first at relative frame **50630** (actual `(0,0)`, reconstructed `(2,2)`), peak absolute error L/R **4662/4262**. Shifts of -4 through +4 samples do not reconcile them. A register-mask-selected dry sum is therefore not an exact reference wet-input tap. The earlier r4wet1 input-substitution conclusions must be read with this limitation; its native replay validation remains valid.

**Observed routing flags.** A second read-only capture reads per-voice boolean fields from debug metadata (voice stride 432 bytes; protobuf tags 25/12/10 at offsets 9/56/58). This is metadata and live data only; no reference DSP source or disassembly was read. Selecting the captured post-volume voice products by the observed tag-25 active mask reconstructs **all 529200 actual input stereo frames exactly**. Selecting them by tag 12 or the sampled EON register instead gives the same 347764 mismatches described above. Tag 12 and the register agree throughout; tag 25 differs from them on 478638 frames. At the first input mismatch, reference sample 234527, voice 2 contributes `(2,2)` to the register-selected reconstruction but its active bit is clear, so the actual input is `(0,0)`.

Starting with the observed initial tag-25 mask and updating only keyed voices to their EON bit at each captured key-on sample reproduces **every active-mask frame exactly**. Moving those updates one frame early or late introduces five differing masks in either direction. This establishes a key-on latch model over this capture, not its universal hardware semantics. The public EON register description assigns voice destinations to mixer alone or mixer plus reverb; it does not establish this observed latch timing. Native currently reads the current EON mask in each `render_frame`. This is a separately measured input-routing distinction, outside the qualifying arithmetic repair in this brief. No native behavior was changed. Reproduction and data: ignored `gate_capture.py`, `voice_gate_layout.py`, `gate_analysis.py`, `gate_events.py`, `gate_first.py`, `gate-input/`, `gate-analysis.json`, `gate-events.json`, `gate-first.json`, all under `build/pc/reverbpar1/`; normal playback/input hashes match the canonical capture.

**Native gate counterfactuals.** A passive native wrapper records EON at the entry to `pc_spu_key_on`, retaining every production statement. Its parts, wet, voice, seed and mixed-WAV files are byte-identical to the previous passive capture. Updating a per-voice gate at that API boundary from the current EON mask, with all key events recorded since boot, reproduces the wrapper's complete gate stream. Replaying native voice products through those gates gives only **78/166** passing active RMS windows (88 failing, 34 quiet), versus baseline 122/167; it resolves 28 original failures but introduces 71. A simple API-key latch is therefore not a demonstrated native repair.

Latching instead at each note's first native render exactly reproduces all 529200 native input frames and leaves the score at **122/167**, with no changed window result (`native-gate/render-key-{counterfactual,input-comparison}.json`). This boundary alone supplies no input correction.

The 38 jingle notes match in order, sample start, pitch, ADSR and volumes; 36 use the same voice index, with allocation first differing at note 17. Native API-time EON agrees with the reference's active bit for 32/38 matched notes, and native render-time EON for 34/38. At the first key, native API EON is off for voices 0 and 2 but is on by their first render; the reference active bits stay off. At notes 3–6, native API EON is off while the matched reference active bit is on. Applying each observed reference note's active bit to its matched native voice at native key time improves the diagnostic to **150/167** (17 failing, 33 quiet), resolving 29 original failures and introducing one. Saved and zero native histories give identical judged counts for both gate controls. Dry/CD/main paths and native voice waveforms/timing stay fixed. These results distinguish gate choice from the remaining waveform/timing differences, but neither control satisfies S20 or authorizes an allocation, ENVX or routing change. Task-local reproduction: `native_gate_capture.py`, `native_gate_analysis.py`, `key_gate_alignment.py`, `note_gate_input.py`; results `native-gate/{counterfactual,note-counterfactual}.json` and `key-gate-alignment.json`, all under ignored `build/pc/reverbpar1/`.

A further offline control moves each matched native note waveform to the reference key sample and uses the observed reference gate. It reaches **157/166** active RMS windows (nine failing, 34 quiet), resolving 44 original failures and introducing eight. This is not a pure timing correction: 16 of 38 segments end at the reference voice's next key before the native segment ends. Input still differs in 348675 stereo frames, with L/R error RMS 870.450/841.366 units. No fitted sample lag or production change is used. Results: `native-gate/note-timing-counterfactual.json`, `note-timing-segments.json`, `input-errors.json`; reproduction `note_timing_input.py`. These are additional bounds on the next input investigation, not S20 acceptance.

| Directly observed input control | Bound and result |
|---|---|
| Common zero RAM/FIR, base cursor, left phase | All 529200 frames: RAM/cursor/wet/FIR/phase/counter exact. Whole trace SHA256 both `3ebb3dc7679449683f9530abf31beabb6169e5df4abef64636a7709ccc554387`; FIR sidecars both `8dbf7e2b0b73269a437bdd16392608a9af4c24eb07c0b3b7a68ad63d24c232f6`. Native equals existing replay. |
| Common actual initial state at reference sample 183897 | All 529200 frames exact. Cursor halfword 262092, phase 1, counter 183897; same 32 mode-2 registers and 0x4080 gains. Trace SHA256 both `4bf972202590ab59f4149f368df9efca9e7d3fd1975dffd6a9312b6adc465502`; FIR sidecars both `ac8e6efebfc11d60b3d5ef7d76606055089010c2082e3227453c8a1139ea7c6f`. Native equals replay and both private units equal every actual reference wet sample. |
| Private reference continuation against untouched game | All 529199 comparable post/prior FIR boundaries and all 119 subsequent 100 ms RAM checkpoints exact. Six shared FIR/phase/counter objects restored byte for byte after the private call; live unit's 168 bytes and all 524288 live RAM bytes unchanged. Canonical normal playback retained. |

These are raw DSP-boundary comparisons, not game-probe `S pass` checkpoint identities or an S20 pass. The common actual-state control is reproduced by committed `tools/pc/reverb_parity.py --seed CAPTURE_DIR --input CAPTURE_DIR/input`; its normalization follows the observed starting phase, not frame zero's phase. The committed input tool's full capture in `direct-input-tool/` and seeded replay in `seed-tool/` reproduce the exact hashes above; `step-tool/` preserves the first zero-history DIFF boundary. Earlier task-local drivers remain under ignored `build/pc/reverbpar1/live_actual_seed.py` and `live_actual_native.py`. The private unit copies the observed unit/RAM, replaces its input-buffer pointer with private storage, and the native replay maps newest-first FIR records into its own ring. The native DSP, reference DSP and live reference RAM remain unchanged. The zero-history control with actual input independently excludes sensitivity to that live seed over the same interval.

The independent public-formula reader also checks every actual-input wet sample, newest output-FIR sample and cursor, plus final RAM, against native from both initial histories. None of its reflection sums or APF prewrites overflows s16 in 529200 frames. With zero/live history respectively, SAME ranges are -25724..24124 / -25733..24114, DIFF -23038..23401 / -23001..23391, APF1 -32650..30234 / -32630..30229, and APF2 -22409..27107 / -22363..27119. Reproduction and bounds: ignored `actual_formula_bounds.py`, `actual-formula-bounds.json`.

**Extended actual-input bound, samples 0–799999 (18.140590 s).** A fresh read-only capture from reference sample zero gives input SHA256 `df0abfb0ac0eb81ca3d0c77962eec6aca79ab74483ffc3271400a133e354c058`; its 183897–713096 overlap is byte-identical to the earlier capture. Starting with either zero RAM/FIR or its captured live seed (cursor halfword 258144, phase/counter 0), native and private Redux agree in every RAM cell, complete FIR record, cursor and wet sample for **800000 frames**. Both equal the existing native replay. The live-seed private wet output equals every actual untouched-game wet sample, and all **799999** comparable actual/private normalized FIR boundaries agree. No new full-interval live RAM checkpoints were captured: the earlier 119-checkpoint claim remains bounded to its original interval. Shared restoration, unchanged live RAM/unit and canonical normal playback all pass.

The extended live-seed trace SHA256 is `b7878c57a128ae20f8b5d012d54962d86a2da0e56a84e1862ac2506f10d847c5`, FIR `20feed897d6f0983b9ea7a425bf9bef8ee3413209b3be17a37f27d5f63fddf1b`; the zero-seed trace is `2a366ef63e8eb0b3f09d74ce5dc98579a6f136c86bab22d902094158a95e0214`, FIR `e481e97ab75c9ad1e4eae31875ffec7e7eecca20fcc76512da17a46c564b29ea`. These seed variants need not equal each other. The independent public reader additionally matches every complete work-area RAM boundary, wet sample, cursor and newest output-FIR sample against native in both runs. The following unclipped intermediate ranges are identical for both extended runs; every outside-s16 count is zero.

| Intermediate | Minimum | Maximum |
|---|---|---|
| SAME reflection sum before IIR | -25733 | 24114 |
| DIFF reflection sum before IIR | -23001 | 23391 |
| Comb sum | -25361 | 26114 |
| APF1 prewrite | -32630 | 30229 |
| APF1 post-add continuation | -24870 | 23945 |
| APF2 prewrite | -22363 | 27119 |
| APF2 post-add continuation | -24100 | 25855 |

Thus none of the saturation locations distinguished by synthetic stress is active in this longer actual-input bound. Evidence: ignored `whole-input/`, `whole-{seed,zero}/`, `whole_parity.py`, `whole_actual_compare.py` and `complete-formula-controls.json`. These remain raw DSP observations, not S20 acceptance or game-state identities.

**CPU-engine control (diagnostic only).** A separate read-only interpreter capture over reference samples 183897–713096 uses the same state, BIOS and unchanged DSP binary. It has input SHA256 `2398acf7e1097a44198c8b730fe145e0b4854b2ca60e25cb93aa99d0280d466e` and playback WAV SHA256 `34e535452935e0a4ae24f93b424ef032473baf443d733617684a896cbf3db24f`, distinct from dynarec. Its 38 key events have the same voice order as dynarec but occur 1–3 samples later. Its own EON-selected products and its own active-selected products **both reconstruct every actual input frame exactly**; active still differs from EON on 102005 frames, but that difference does not change the input sum. The same key-on latch model exactly predicts all active masks, with five mismatches at either +/-1-frame event shift. Therefore the dynarec routing distinction must not be generalized to another CPU engine or to hardware. The 38 interpreter notes also match native in order, sample start, pitch, ADSR and volumes (36 voice indices agree). Native render-time EON agrees with all 38 observed interpreter active bits, while API-key EON agrees with 30. Against this interpreter WAV, the separately labeled retimed 222.7–232.7 s diagnostic reaches **152/167** active RMS windows (15 failing, 33 quiet) and 21/21 bands per channel, with envelope correlation 0.994; it still prints `wet-compare: FAIL (native 222.7..232.7 s)`. Thus the input distinction depends on CPU engine, and correcting a gate alone is not an established repair. Evidence: `interpreter-key-gate-alignment.json`, `interpreter_note_waveforms.py`, `interpreter-wet-diagnostic.log` under the task evidence root.

The interpreter input also exercises a real captured-input saturation boundary, so the dynarec arithmetic-exact bound above is explicitly engine-specific. From its common captured live state, the first RAM/FIR difference is **132697**, APF2 L cell 2601: native **2881**, reference **3209**; first wet difference is 132703. Common filtered input 1327 gives Lin -1327; SAME -6320 and DIFF -1346 agree. Comb -22187 and APF1 delay 17206 yield APF1 prewrite **-33276**, stored as -32768 in both. Native's wide continuation is -4242; saturating that prewrite before continuing gives -3914, predicts APF2 **3209**, and output-volume **-4840** versus native **-4941**. This is the same against-formula APF1 working-value hypothesis, not an authorized native correction.

Every one of the 529199 comparable private/actual interpreter FIR boundaries and 120 passive actual RAM checkpoints agrees, independently validating the continued private unit. The unmodified public reader matches every native work-area RAM cell, wet sample, cursor and newest FIR value; the saturation hypothesis matches those fields against private Redux for all 529200 frames. Only APF1 prewrite crosses s16 (two occurrences, minimum -33276); all other tested intermediate bounds remain in range. Native/reference isolated wet differs in 147 stereo frames, only L, peak 103 units and RMS 0.310755 units; R is exact. Native replay is exact and private-probe restoration/normal dynarec playback remain canonical. Evidence: ignored `interpreter_capture.py`, `interpreter_analysis.py`, `interpreter_formula.py`, `interpreter_boundary_compare.py`, `interpreter-{input,seed}/`, `interpreter-analysis.json`, `interpreter-formula-controls.json`, `interpreter-boundary-comparison.json`. This engine comparison does not replace the prescribed dynarec mixed-WAV acceptance check, establish an audible cause, or authorize changing S18 rule T.

The `fresh-native/native.wav` render was produced at revision `b1d7423c7c`.
From that render to the reverbpar1 reported tip `568f5642bf`, the source,
header and configuration delta consists of FAKEMATCH marker comments and
`src/pc/functest/st12_Stg_intro_step.c`; the native DSP is unchanged.

**Fresh route and input swap.** Repeating the documented `$P` game-over route at this range's native code produces sequence play at vblank **13361** (pass 6608), compared with old vblank **13679** (pass 6767): 318 vblanks/5.3 s earlier. The route enters LIVE only two vblanks earlier (9011 versus 9013), but reaches death state 9 step 0 already 316 vblanks earlier (12997 versus 13313); most of the shift precedes jingle dispatch. These are logged timing boundaries, not a claim about their cause. The native DSP files are unchanged. The required fixed 228–238 s comparison aligns native 228.000 = Redux 9.990 and FAILs: **15/122** active channel-windows within 1 dB, 107 failing, 78 quiet; spectra **20/21** each channel (160 Hz L -6.28 dB, R -4.70 dB). Last line: `wet-compare: FAIL (native 228..238 s)`. A separate retimed diagnostic uses 222.7–232.7 s and aligns Redux 5.170: **122/167**, 45 failing, 33 quiet; spectra **21/21** per channel; last line `wet-compare: FAIL (native 222.7..232.7 s)`. This diagnostic does not change the prescribed acceptance window or authorize a release.

A passive native tap at 221.7–233.7 s supplies the whole retimed phrase. Its saved-state/native-input replay is exact. Holding its dry/CD/main paths fixed and substituting the actual reference input gives **160/166** judged channel-windows within 1 dB (six failing, 34 quiet), resolving **44 of the original 45 failures and introducing five**. Zeroed history, saved native history and actual reference history give the same counts in the judged interval. The six failures are right-channel windows at native 223.7, 223.8, 223.9, 228.4, 228.5 and 229.0 s; the last corresponds to the old 234.3 R dry-timing window. These are counterfactual RMS figures with a fixed diagnostic anchor, not complete mixed-WAV/spectral acceptance. They bound the next investigation to the observed key-on routing distinction, remaining voice timing and residual dry timing, rather than an unsupported correction to reverb arithmetic.

Additional ignored evidence: `live-input/comparison.json`, `live-input/lags.json`, `direct-zero/result.json`, `live-actual-seed/result.json`, `actual-comparison.json`, `boundary-comparison.json`, `fresh-native/{capture,wet-compare,retimed-diagnostic}.log`, `fresh-aligned/direct-swaps.json`; live-state comparison files reside in `live-actual-seed/`. The current route's fresh PCM is not byte-identical to the old capture after retiming, so matching rounded acceptance counts are not a claim of identical game runs.

**Wider interpreter and mixed-parts controls.** Over samples 0–799999, observed active-selected products remain exact for every actual input frame, but EON-selected reconstruction differs in **22172** frames, first 18436 (peak L/R 2824/4550, RMS 95.8938/128.4024). Thus the preceding EON-exact statement is specific to its 12-second jingle interval, not the whole interpreter recording. All 110 key events preserve dynarec voice order, with interpreter times 1–43 samples later. Input SHA256 is `0776b1fd4938374f74f73d997a9252f25835871f30f7f13db1d9d43a10b47541`; overlapping input/FIR/gates and the whole normal WAV, voices and wet outputs reproduce the earlier interpreter capture exactly. Native first differs at absolute sample **316594** (the earlier interval's 132697), with the same APF2 L 2881/3209 boundary; wet first differs at 316600. Both zero/live 800000-frame controls match the public reader at every native RAM/wet/cursor/newest-FIR boundary, while the intermediate-clipping hypothesis matches Redux. Actual/private wet is exact across all 800000 frames, FIR across 799999 boundaries and passive RAM at 181 checkpoints. Native differs from actual wet on 147 L frames only, peak 103 and full-interval RMS 0.252745.

Holding the interpreter's own dry/CD/main parts fixed, that APF1 arithmetic difference changes **no** active 100 ms RMS judgement (168 active channel-windows); the largest absolute level change is 0.0000118613 dB. This is an isolated diagnostic, not S20 mixed-window acceptance. At the existing retimed native anchor, substituting actual interpreter input scores **155/167** active RMS windows: it resolves all 15 original failures but introduces 12. Saved, zero and native-formula-at-reference-history variants have the same judged counts; the last uses the native wet vector whose complete public-reader boundary comparison is above, not a claim of exact reference arithmetic. The unchanged native-input control remains 152/167. Engine choice and input replacement therefore do not establish a repair. Evidence: `interpreter-whole-{input,seed,zero}/`, `interpreter-whole-{analysis,formula-controls,boundary-comparison}.json`, `interpreter-parts-control.json`, `interpreter-swaps/`, and `interpreter-input-swap.log` under the task evidence root.

**Ruled 2026-11-27 (user: no intermediate saturation; the "Rules" row and the r4ref1 ruling above).** The question was (hybrid rule, 2026-10-02): may native saturate the reflection sum before IIR, comb sum, APF1/APF2 prewrite working values and/or APF1/APF2 post-add continuations to follow these Redux observations, despite psx-spx's memory-only saturation formula? This is a decision about synthetic stress parity; the measured dynarec jingle input does not exercise these observed divergences; the separate interpreter input does exercise APF1 prewrite saturation. This study left the measured S20 discrepancy in place. The task made no DSP change. Group-9 ENVX, allocation and S18 rule T remained intact.

Evidence under ignored `build/pc/reverbpar1/`: `impulse-history3`, `step-history`, `measured-history`, each with `result.json`, `native.trace`, `redux.trace`, FIR sidecars and restoration/playback log; the differing cases also have `stage.json`. Step native/reference trace hashes are `5a90c1bc1d1e9eba95d203f5d6bcfd8bff4d7fb9f7427d9ea775da17f515753c` / `669e71bd77ca045a37e4638af3596e7b6624f18fc44a79a0538868d834996f39`; reconstructed-input hashes are `5ee742da77e85f8fe8f44096f35e3e019167ad9a30ddae71878b81bf2b158ecf` / `ec9de683d12ba6f9d1411c88de3135b871c283a35c57b17cec3b30a0ba9e4b05`. These are diagnostic data, never committed. The baseline R4a comparison continues to use complete mixed WAVs and its ruled global alignment/tolerances; zero-state controls do not replace that acceptance check.


## R4a KON to EON store clocks (m7-r4kongap1 r1)

Diagnostic measured 2026-11-27 in `farmhits`; no production rule or acceptance window changed.
Redux `6a5223a169b6fff6001128f505c5906f586a424d` plus the five local patches has tracked tree
`61c324c1847c632bf477708987ca82de63bc57c9` (independent private-index patch application equals the built tree).
Patch `0005-spu-store-clock.patch` only adds an opt-in stderr observation in our existing capture hook, after
`syncCapture` and before the register store. It records CPU cycle, completed frames, cycles since the preceding sample
boundary, register, previous value, new value and PC. No debugger, breakpoint or interpreter switch: the normal dynarec
WAV is byte-identical to the r4ref1 reference. The clock epoch is cycle 8,228,879,932 and one sample is 768 CPU cycles;
all 881,871 frames complete. The synthetic recorder test checks opt-in behavior, exact boundary records and unchanged
clock/register values. The analyzer refuses inconsistent epochs, missing/duplicate completion, partial/incorrect-length
taps, unpaired keys and an EON value inconsistent with the observed first-frame boundary.

The earlier report's “44 jingle key-ons” includes **38 phrase key-ons** (15 KON groups, samples 234,458–437,288) and
**six later menu-tone key-ons** (voice 17, samples 734,524–881,260). The full table below reports all 44. The last menu key
has no following EON before capture ends; it is recorded as absent, not assigned an invented gap. Menu gaps are not the
sequencer's KON→EON instruction path and do not define the candidate rule.

**Measured determinant.** Every one of the 38 phrase notes has the same **121-cycle** low-KON to low-EON gap,
from PC `8006a810` to PC `80072cc4`. KON low/high and EON low/high stores are each one cycle apart. There is no observed
gap extension in these 15 groups to attribute to a CD/IRQ interruption. KON phase is variable; 32 notes have EON in the
same sample, six in the following sample (opening voices 0–2 at phase 663, then voices 8–10 at phase 750).
Among eight notes whose own EON bit changes, four use the new bit and four the old bit, confirming the prior split.
SPUCNT has **no store in any phrase tick**: its last preceding store is cycle 8,399,935,202, sample 222,728+166/768,
`c0a1→c081`, PC `80069fe8`; `c081` (bit 7 enabled) holds throughout the phrase. There is no following SPUCNT store in
the phrase itself. The final phrase group is followed much later by a SPUCNT store at sample 657,789, before the first
menu key; the table preserves that interval observation. It gives the first-frame full EON and SPUCNT as well as its inferred send.
The inference is the independently verified first-frame latch model (`r4_send.py`), not a direct private-voice-flag probe.

**Candidate [R], not adopted:** for this sequencer path, latch the EON bit and SPUCNT bit 7 at the first SPU boundary
after KON; the following EON store is 121 CPU cycles later, so use its new bit for KON phases 0–646 and its old bit for
phases 647–767 (an EON store exactly at the boundary occurs after that first frame).
The record's cycle/sample/phase identity and wet-tap values confirm this for all 38 phrase keys. This measures Redux's
ordering; native still lacks a CPU sub-tick phase model. It establishes neither a universal hardware delay nor an
instruction-count explanation outside the measured store path.

### Scratch diagnostic and windows

All three scratch executables link the current native game and production SPU DSP. An observed-only copy of the mixer
adds an effective-send override: (a) leaves the production first-frame latch alone; (b) holds native EON/SPUCNT from the
KON store for every key; (c) uses (a) except on the phrase, where each measured boundary-crossing decision chooses
between native store-time and first-frame EON. c matches note identity (start, pitch, ADSRs, L/R volumes) and relative
sample position within 600 samples; all 38 match exactly once, including changed physical voice allocation. It fails
closed on a missing/ambiguous phrase match. The 600-sample bound is a trace association check, not an audio tolerance.
It **transfers the reference phases**, rather than predicting them from native execution, and retains native EON history.
No recorded Redux send value is forced into native. Thus c is a trace-driven timing diagnostic, not a shippable rule.
The dry/CD/main-gain fields are identical across a/b/c; all per-voice product files have SHA-256
`062618b9db42f5a664e2517e2386e66d36ed2ca4da3c52acae29ef715441e852`.

Native first key is sample 9,827,533 (222.84655328798186 s), vblank 13,371. Each re-anchored window starts **exactly**
there and lasts ten seconds; the old 222.7–232.7 diagnostic started 146.55 ms earlier and has different 100 ms bins.
Both windows use unchanged `wet_compare.py`, global envelope alignment, −60 dBFS floor, ±1 dB RMS and ±3 dB bands.
The reference alignment remains on its existing 10 ms envelope grid (a/c anchored: Redux 5.300 s; b: 5.320 s).
Area level is the same independent R3 54-pair statistic for both audio windows, offset 1,528, with native snapshots
at vblanks 13,342–13,692. A compliant area level alone is not the area's full PASS: all three area commands return FAIL.

| Option | Native audio window | RMS channel-windows | Bands L | Bands R | Area dB | Envelope correlation | Audio verdict |
|---|---|---|---|---|---|---|---|
| (a) | 228–238 s | 15/122 | 20/21 | 20/21 | -0.40 | 0.895 | FAIL |
| (a) | first KON: 222.846553288–232.846553288 s | 114/166 | 21/21 | 21/21 | -0.40 | 0.965 | FAIL |
| (b) | 228–238 s | 10/122 | 20/21 | 18/21 | -4.70 | 0.889 | FAIL |
| (b) | first KON: 222.846553288–232.846553288 s | 64/166 | 21/21 | 18/21 | -4.70 | 0.929 | FAIL |
| (c) | 228–238 s | 17/122 | 20/21 | 20/21 | -1.99 | 0.897 | FAIL |
| (c) | first KON: 222.846553288–232.846553288 s | 144/166 | 21/21 | 21/21 | -1.99 | 0.969 | FAIL |

The fixed window loses the opening phrase and judges 24 native-above-floor/reference-below-floor channel-windows under
every option. Anchoring improved correspondence. Each option in this study failed the diagnostic. c improves anchored RMS by 30 windows versus
a while worsening area level by 1.59 dB. The first anchored c failure is the opening 100 ms L window: native −30.48 dBFS,
reference −32.85 dBFS (+2.36 dB, globally aligned reference 5.300 s). The remaining EON-history differences identified by
the latch report (voice 6 at reference 242,554 and voice 8 at 285,900) remain a separate investigation; this diagnostic
did not establish the result of correcting those differences.

**Question 1 recommendation:** retain (a) as production pending a ruling; reject a switch to (b). The measured 121-cycle
phase rule is a useful next diagnostic, but c's remaining failures and worse area level do not justify adopting it as
production. A follow-up must explain native phase assignment and EON history before proposing that rule.
**Question 2 recommendation:** authorize a separate change to anchor S20's ten-second window to its first jingle KON,
with the same tolerances and global comparison. This corrects the stale route window; it does not turn this FAIL into PASS.

Reproduce (all captures and scratch binaries remain ignored under `build/pc/r4kongap1/`):

```sh
make redux # applies all tools/redux-patches automatically; no manual patch step
MML_REDUX_SPU_STORES=1 .venv/bin/python tools/pc/r4_play.py --headless --unlimited \
  --spu-wav build/pc/r4kongap1/redux.wav --spu-parts build/pc/r4kongap1/redux.parts \
  --spu-voices build/pc/r4kongap1/redux.voices --spu-wet build/pc/r4kongap1/redux.wet --log build/pc/r4kongap1/redux.log
.venv/bin/python tools/pc/r4_kon_gap.py build/pc/r4kongap1/redux.log build/pc/r4kongap1/redux.wet
# Repeat --build a, b, c; TMPDIR is the task's assigned scratch root.
.venv/bin/python tools/pc/r4_kon_gap.py build/pc/r4kongap1/redux.log build/pc/r4kongap1/redux.wet \
  --build c --out build/pc/r4kongap1/c
P="--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --press pass:4600 UP,100 \
   --press pass:5100 CROSS,8 --press pass:5250 CROSS,8 --press pass:5320 RIGHT,8 --press pass:5380 CROSS,8 \
   --press pass:5500 UP,80 --press pass:5620 RIGHT,30 --press pass:5700 LEFT,60 --press pass:5800 DOWN,60 \
   --press pass:5900 SQUARE,8 --press pass:5980 R2,30 --press pass:6080 R2+SQUARE,10 --press pass:6200 CROSS,8 \
   --press pass:6300 CIRCLE,8 --press pass:6400 R1,30 --press pass:6480 L1,30 --press pass:6560 L2,30 \
   --press pass:6640 TRIANGLE,8"
mkdir -p build/pc/r4kongap1/c/snaps
.venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7600 \
  --program build/pc/r4kongap1/c/pc_game --log build/pc/r4kongap1/c/native.log --trace-state -- \
  --trace-sound --audio-wav build/pc/r4kongap1/c/native.wav --spu-snaps 13342-13692 build/pc/r4kongap1/c/snaps
# Repeat the build and native render with a and b in place of c.
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4kongap1/redux.wav \
  --native build/pc/r4kongap1/c/native.wav --start 222.84655328798186 --end 232.84655328798186
# Repeat with --start 228 --end 238 and both other options.
.venv/bin/python tools/pc/reverb_area.py --redux /home/chris/MML1-lane3/build/pc/libsnd-reverb \
  --native build/pc/r4kongap1/c/snaps --offset 1528 --require
```

### All 44 recorded key-ons

“Sample+phase/768” is completed frames plus the fraction of the next sample period elapsed at the store, not a rounded
sample timestamp. Following EON means the same-half EON store before the next nonzero KON. Following SPUCNT uses that same interval: after KON and before the next nonzero KON, or capture end.
Absence means no store in that interval (including the six menu keys), not no store in the tick;
its held value is observed in every first-frame wet record.

| Voice | KON cycle; sample+phase/768 | EON cycle; sample+phase/768 | EON gap cycles / samples | Following SPUCNT before next KON/capture end: cycle; sample+phase/768 (value) | First-frame EON / SPUCNT; latched send |
|---|---|---|---|---|---|
| 0 | 8408944339; 234458+663/768 | 8408944460; 234459+16/768 | 121 / 1 | none before next KON/capture end | 006ac2 / c081; 0 |
| 1 | 8408944339; 234458+663/768 | 8408944460; 234459+16/768 | 121 / 1 | none before next KON/capture end | 006ac2 / c081; 1 |
| 2 | 8408944339; 234458+663/768 | 8408944460; 234459+16/768 | 121 / 1 | none before next KON/capture end | 006ac2 / c081; 0 |
| 3 | 8409517881; 235205+509/768 | 8409518002; 235205+630/768 | 121 / 0 | none before next KON/capture end | 006adf / c081; 1 |
| 4 | 8409517881; 235205+509/768 | 8409518002; 235205+630/768 | 121 / 0 | none before next KON/capture end | 006adf / c081; 1 |
| 5 | 8412328652; 238865+400/768 | 8412328773; 238865+521/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 6 | 8415161590; 242554+186/768 | 8415161711; 242554+307/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 7 | 8418547943; 246963+427/768 | 8418548064; 246963+548/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 2 | 8447897027; 285178+391/768 | 8447897148; 285178+512/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 5 | 8447897027; 285178+391/768 | 8447897148; 285178+512/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 6 | 8447897027; 285178+391/768 | 8447897148; 285178+512/768 | 121 / 0 | none before next KON/capture end | 006aff / c081; 1 |
| 8 | 8448451882; 285900+750/768 | 8448452003; 285901+103/768 | 121 / 1 | none before next KON/capture end | 006aff / c081; 0 |
| 9 | 8448451882; 285900+750/768 | 8448452003; 285901+103/768 | 121 / 1 | none before next KON/capture end | 006aff / c081; 1 |
| 10 | 8448451882; 285900+750/768 | 8448452003; 285901+103/768 | 121 / 1 | none before next KON/capture end | 006aff / c081; 0 |
| 11 | 8476671669; 322645+377/768 | 8476671790; 322645+498/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 12 | 8476671669; 322645+377/768 | 8476671790; 322645+498/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 13 | 8476671669; 322645+377/768 | 8476671790; 322645+498/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 11 | 8477245405; 323392+417/768 | 8477245526; 323392+538/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 12 | 8477245405; 323392+417/768 | 8477245526; 323392+538/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 14 | 8477245405; 323392+417/768 | 8477245526; 323392+538/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 2 | 8505465398; 360137+250/768 | 8505465519; 360137+371/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 5 | 8505465398; 360137+250/768 | 8505465519; 360137+371/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 6 | 8505465398; 360137+250/768 | 8505465519; 360137+371/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 8 | 8506594140; 361607+32/768 | 8506594261; 361607+153/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 9 | 8506594140; 361607+32/768 | 8506594261; 361607+153/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 10 | 8506594140; 361607+32/768 | 8506594261; 361607+153/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 1 | 8534814113; 398351+613/768 | 8534814234; 398351+734/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 4 | 8534814113; 398351+613/768 | 8534814234; 398351+734/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 7 | 8534814113; 398351+613/768 | 8534814234; 398351+734/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 11 | 8535369035; 399074+271/768 | 8535369156; 399074+392/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 12 | 8535369035; 399074+271/768 | 8535369156; 399074+392/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 13 | 8535369035; 399074+271/768 | 8535369156; 399074+392/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 5 | 8563588980; 435819+56/768 | 8563589101; 435819+177/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 6 | 8563588980; 435819+56/768 | 8563589101; 435819+177/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 9 | 8563588980; 435819+56/768 | 8563589101; 435819+177/768 | 121 / 0 | none before next KON/capture end | 007fff / c081; 1 |
| 5 | 8564717694; 437288+578/768 | 8564717815; 437288+699/768 | 121 / 0 | 8734061961; 657789+77/768 (c0a1) | 007fff / c081; 1 |
| 10 | 8564717694; 437288+578/768 | 8564717815; 437288+699/768 | 121 / 0 | 8734061961; 657789+77/768 (c0a1) | 007fff / c081; 1 |
| 14 | 8564717694; 437288+578/768 | 8564717815; 437288+699/768 | 121 / 0 | 8734061961; 657789+77/768 (c0a1) | 007fff / c081; 1 |
| 17 | 8792994670; 734524+306/768 | 8793296677; 734917+489/768 | 302007 / 393 | none before next KON/capture end | 007fff / c081; 0 |
| 17 | 8814254630; 762206+490/768 | 8814743796; 762843+440/768 | 489166 / 637 | none before next KON/capture end | 007fff / c081; 0 |
| 17 | 8835702184; 790133+108/768 | 8836190918; 790769+394/768 | 488734 / 636 | none before next KON/capture end | 007fff / c081; 0 |
| 17 | 8857149316; 818059+72/768 | 8857638050; 818695+358/768 | 488734 / 636 | none before next KON/capture end | 007fff / c081; 0 |
| 17 | 8878596437; 845985+25/768 | 8879085171; 846621+311/768 | 488734 / 636 | none before next KON/capture end | 007fff / c081; 0 |
| 17 | 8905687778; 881260+166/768 | none before capture ends | n/a | none before next KON/capture end | 007fff / c081; 0 |

## R4a EON history before voices 6 and 8 (m7-r4hist1)

The differing pre-KON bits come from an earlier **voice-allocation difference**, not different reverb flags on the two jingle
notes. A matching five-note stage-music group assigns its last, dry tone to native voice 6 but Redux voice 8. EON was `6bce`
on both sides immediately before that group; its writes become native `6b9e` and Redux `6ade` (XOR `0140`). Subsequent music
writes preserve those two bits until the jingle. This localizes the history's origin to allocation/release state; it does not
yet establish which allocator input first diverged or justify a production correction.

Evidence uses the retained normal-dynarec r4kongap1 capture (patches 0001–0005), plus an observational private native build.
`tools/pc/r4_eon_history.py --build build/pc/r4hist1` recompiles only a private sequencer object and wraps KON/EON calls;
`MML_R4_EON_TRACE=1` records sample, vblank, driver tick, pending masks, note/channel inputs and keyed register identities.
Its generated files stay outside production objects. The complete documented game-over route reaches all 21 presses and
7600 frames. `build/pc/r4hist1/native.wav` is byte-identical to r4kongap1 option a (SHA256
`c26a146586a881078ee34a872a58e4238551de6118ef4581033aa9188b755d12`); this recorder changes no send decision.

| Event | Redux sample; playback vblank | Native sample; vblank; flush tick | Low KON; EON before → after (Redux / native) |
|---|---|---|---|
| Earlier five-note music group | 62496; 86 | 9657013; 13139; 13138 | `013c` / `007c`; `6bce→6ade` / `6bce→6b9e` |
| First jingle group | 234458; 320 | 9827533; 13371; 13370 | `0007`; `6ac2→6ac7` / `6b82→6b87` |
| Next group | 235205; 321 | 9828268; 13372; 13371 | `0018`; `6ac7→6adf` / `6b87→6b9f` |
| Voice 5 | 238865; 326 | 9831943; 13377; 13376 | `0020`; `6adf→6aff` / `6b9f→6bbf` |
| Voice 6 | 242554; 331 | 9835618; 13382; 13381 | `0040`; `6aff→6aff` / `6bbf→6bff` |
| Voices 2, 5, 6 | 285178; 389 | 9878248; 13440; 13439 | `0064`; `6aff→6aff` / `6bff→6bff` |
| Voices 8, 9, 10 | 285900; 390 | 9878983; 13441; 13440 | `0700`; `6aff→6fff` / `6bff→6fff` |

Redux EON follows low KON by 121 CPU cycles, at sample/phase `242554+307/768` and `285901+103/768`; corresponding KON
phases are `186/768` and `750/768`. Native writes both in one flush without an intervening sample. High halves remain zero.
Reference playback vblanks 331/390 are +11/+70 from first jingle KON; native vblanks and flush ticks have exactly those
offsets. Native dispatch precedes flush by one tick (Rule T); the two notes dispatch at vblank/tick 13381/13381 and
13440/13440. Redux's capture does not expose its absolute driver counter: its flush ordinals are aligned using the keyed
groups and playback vblanks, not a claimed read of that counter. The earlier music group is 234 playback vblanks before
the jingle versus 232 native vblanks, so a single global offset must not be imposed on that earlier interval.

The first group's five keyed identities (start/pitch/ADSR/volumes) match exactly except the final voice number. That dry
tone is start 340128, pitch 2048, ADSR 33023/24523, volumes 1764/1764; native dispatch is access 0, sequence 0, channel 6,
program 1, tone 1, key 36, velocity 122, mode 0, reader position 1298984, wait 0. At the targets, native voice 6 is
channel/program/tone 2/2/0, key 55, velocity 106, mode 4, position 1290335; voice 8 is 0/0/2, key 60, velocity 100,
mode 4, position 1290355. Their keyed register identities match Redux exactly, including start/pitch 434560/2225 and
342256/4096 respectively. Positions are measured addresses, not copied sequence data.

The write path is the driver's `SsSeqCalledTbyT` → `func_800725E0` → key write at PC `8006a810`, then
`SpuSetReverbVoice` at PC `80072cc4`. Native equivalents are `note_on` → `pick` → `seq_key_on` → next `seq_key_flush`
in `src/pc/psyq/libsnd_seq.c`. Flush computes `(old & ~on) | (seq_rvb & on)`: it preserves unkeyed history even after
key-off. Both target tones request reverb. Therefore voice 6's differing **pre-write** bit is repaired by its own EON store
before the first native sample; its first-sample own bit is 1 on both sides. Voice 8's first-sample bit remains native 1
versus Redux 0 because Redux's EON crosses the sample boundary. The older “Redux 1 versus native 0” voice-6 observation
describes the value at KON, not the final first-sample send; it must not be treated as a separate failing latch at voice 6.

Next measurement (now recorded below by m7-r4alloc1): Redux uses `--alloc-input`, loading
`redux/r4_alloc_input.lua` in interpreter/debugger mode. Exec observations at allocator entry `800738f8` read the
libsnd table at `800a33e0 + 54*voice` (found from the user EXE allocator loads), before the group whose KON is reference
sample 62496. Native uses the private recorder. Immediately before the dry tone's allocation, record both drivers' candidate voices 6–8: active/held/pending,
priority, ENVX, envelope phase, note age and same-tick status; correlate their prior key-offs and the two-vblank music/jingle
interval difference. Native `pick` first chooses inactive, unheld, unqueued voices whose phase is OFF or RELEASE with ENVX 0,
then priority/envelope/age candidates. Current captures do not distinguish a release-tail difference from an earlier ownership
or tick difference. Do not clear EON globally or force voice numbers. The study attempted no behavioral fix and left the separate KON/EON boundary question open. The option-a figures in the preceding table apply to this WAV.

Reproduce after `make pc` (set `TMPDIR` to the assigned task scratch root): build as above, run the documented game-over
route with `--program build/pc/r4hist1/pc_game`, `--trace-state -- --trace-sound --audio-wav build/pc/r4hist1/native.wav`,
then `.venv/bin/python tools/pc/r4_eon_history.py --redux build/pc/r4kongap1/redux.log --native build/pc/r4hist1/native.log`.
The optional `--native-vblanks START END` and `--reference-samples START END` select other trace intervals.


## R4a allocator inputs (m7-r4alloc1)

The dry tone's differing voice is downstream of a **library-visible ENVX difference one chord earlier**. At the earlier
request, native sees a nonzero release tail on voices 6/8 and takes 7/9; Redux's cached ENVX is zero and it takes 6/7.
Six score ticks later, native therefore has voice 6 free while Redux has it releasing from that newer chord, so the dry
layer lands on native 6 versus Redux 8. This predates the two-vblank music/jingle interval difference.

`tools/pc/r4_alloc_input.py --build build/pc/r4alloc1` extends the private native recorder without changing production
objects. `r4_play.py --alloc-input` opts into `redux/r4_alloc_input.lua`; normal playback stays unchanged. Retail
allocator `800738f8` reads the table at `800a33e0`, stride 54: +2 allocation age, +6 cached ENVX, +26 priority,
+29 ownership/state. Flush `800725e0` refreshes ENVX through `SpuGetVoiceEnvelope`; its actual load is observed at
`80072d44`, after the MIPS load delay, before the result store. Queued on/off masks are `8009ae40`/`800c5680`.
Age resets on allocation, so age 0 marks a same-tick predecessor here. Raw state 0 is unowned, state 1 is score-owned;
no candidate 6–8 in the dry request is held or pending (both masks zero). Mixer phase/level come from selected scalar
fields of the public save-state schema, immediately before allocation; no RAM/PCM payload is printed. Redux phases
are 0 attack, 1 decay, 2 sustain, 3 release, 4 stopped; native phases are 0 off through 4 release.

Captures: `build/pc/r4alloc1/{native,redux,control}.log` and WAVs. Redux uses interpreter mode because of Exec observations;
the group corresponding to old sample 62496 is sample 62497 here. Capture-relative allocation frame 84 precedes its
hardware KON (not the previous capture's rounded vsync label 86).

| Before dry allocation | Native vblank/tick 13138, sample 9656278 | Redux frame 84, request 24 |
|---|---|---|
| voice 6 | inactive; held/pending/on/off 0; priority 0; ENVX 0, OFF; serial 1108; on/off tick 12778/13126; same-tick 0 | state 0; queued on/off 0; priority 0; cached ENVX 21183; mixer RELEASE 20959; age 5; same-tick 0 |
| voice 7 | inactive; held/pending/on/off 0; priority 0; ENVX 21007, RELEASE; serial 1195; on/off tick 13132/13135; same-tick 0 | state 0; queued on/off 0; priority 0; cached ENVX 26927; mixer RELEASE 26711; age 4; same-tick 0 |
| voice 8 | inactive; held/pending/on/off 0; priority 0; ENVX 0, OFF; serial 1107; on/off tick 12778/13126; same-tick 0 | state 0; queued on/off 0; priority 0; cached ENVX 0; mixer STOPPED 0; age 93; same-tick 0 |

Native serial counts and Redux allocation ages have different origins/directions; no equality is claimed. Four earlier
notes in this group occupy voices 2–5 on both drivers; native records them active/on/same-tick, Redux state 1/age 0
for the latest predecessor. Thus neither a same-tick protection nor a pending bit selects 6 versus 8.

Walkback: at native 13132, voices 6/8 have ENVX 3367, RELEASE, last keyed 12778 and released 13126; the next two notes
take 7 and 9. At Redux frame 78/request 18, voice 6 has state 0, priority 0, cached ENVX 0, age 86, both queues 0,
but mixer RELEASE 3287; voice 8 is likewise cached 0/mixer 3287 (age 87). Requests 18/19 take 6/7.
The **cached/register-versus-mixer disagreement already exists at loaded frame 0**: voices 6/8 are state 1,
cached ENVX 0 but mixer SUSTAIN 32767 (ages 69/70). At frame 72 both are unowned with cached 0 while still mixer
SUSTAIN 32767; their release reaches approximately 3300 six ticks later on both sides. This rules out an inherently
faster native release tail as the explanation for that chord. The remaining boundary is Redux's library-visible ENVX
history for the long-held notes, at or before the loaded snapshot; distinguishing save/load reconstruction from the
preceding live run needs a new capture beginning before those notes. The related register/mixer distinction is already
documented in [the allocator study](sound-d9-alloc.md#group-9-a-redux-envx-deviation-m), but this capture does not prove
the identical underlying cause. No clear native bug is established, so no scratch behavioral fix is proposed or tested.
The prior option-a fixed and first-KON-window figures apply to the earlier capture.

Reproduce after `make pc` and `make redux`, with `TMPDIR` set to the assigned scratch root:

```sh
.venv/bin/python tools/pc/r4_alloc_input.py --build build/pc/r4alloc1
MML_REDUX_SPU_STORES=1 .venv/bin/python tools/pc/r4_play.py --headless --unlimited --alloc-input \
  --spu-wav build/pc/r4alloc1/redux.wav --log build/pc/r4alloc1/redux.log
# Set P to the explicit game-over route in the reproduction block above.
MML_R4_EON_TRACE=1 .venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7600 \
  --program build/pc/r4alloc1/pc_game --log build/pc/r4alloc1/native.log --trace-state -- \
  --trace-sound --audio-wav build/pc/r4alloc1/native.wav
# Control: replace --alloc-input with --interpreter and use control.wav/control.log.
```

Observation control: recorder and plain interpreter captures are byte-identical WAVs,
SHA-256 `34e535452935e0a4ae24f93b424ef032473baf443d733617684a896cbf3db24f` (881871 frames).
Native diagnostic WAV matches r4hist1’s unchanged capture,
SHA-256 `c26a146586a881078ee34a872a58e4238551de6118ef4581033aa9188b755d12`.
Actual retail ENVX loads for voices 6/8 are 0 at frames 0, 72 and 78; at frame 84 voice 6 reads 21183 and voice 8 reads 0.
These observations change no allocator input, register write or production DSP rule.


## R4a ENVX origin across save/load (m7-r4origin1)

Classification **(a): Redux state-load artifact in the tested playback setup**. Reload in the
same process at the very cycle that created the state left 32767 visible. That control cannot
distinguish restoration from a load that leaves the live register untouched. A follow-up can
reload the boundary state later in the live process (around 14650, after verifying that voices
6/8 have changed) and check whether the registers return to 32767, keep the later value or read zero.
S20's reference starts from `build/pc/r4-state/pre-jingle.state`, saved at route vsync 14580,
cycle 8228879932. The documented boot route reaches the notes before that snapshot: the last
KON including voice 6 is at 14305 (mask 0x007d40), and voice 8 also at 14305.
The observer begins at 13000, before those key-ons; the underlying libsnd log begins at boot.

| Observation, voices 6 / 8 | Library cache | Actual CPU ENVX loads | Mixer |
|---|---|---|---|
| Live before save at 14580 | 32767 / 32767 | 32767 / 32767 at 14579 (before), 14580 and 14581 (after) | sustain 32767 / 32767 |
| After creating state, same cycle | 32767 / 32767 | subsequent live loads remain 32767 | sustain 32767 / 32767 |
| Same-process reload, same cycle | 32767 / 32767 | subsequent loads remain 32767 | sustain 32767 / 32767 |
| Fresh process loads that live state with r4_play | refresh becomes 0 / 0 | 0 / 0 at loaded frames 0 and 1 | earlier chord at frame 78 still has release 3287 / 3287 while cache is 0 / 0 |

At the boundary the live allocation ages are 69/70, owner 1, mixer on 1/stop 0, matching
the earlier loaded capture's ages and envelope. These are selected sound observations, not a
full game-state identity claim. Fresh load reproduces the earlier request-18 candidate split:
voices 6/8 have cached 0 despite mixer release 3287. Loading the newly created state eliminates
the age of the snapshot as a necessary cause. The fresh run used `r4_play.py --alloc-input` with
`r4_alloc_input.lua` and loaded on the first running vsync after BIOS start. The live controls
used `redux_libsnd.py` with `libsnd_probe.lua` and `r4_origin.lua`. A fresh load of the same boundary
state under the origin observer would help distinguish process lifetime from harness differences.
This does not prove real hardware ever exposes zero under these sustained notes.

Evidence stays ignored under `build/pc/r4origin1/`: `live/redux.log`, `reload/redux.log`,
`{live,reload}/capture/libsnd.log`, their `boundary.state`, and `fresh.log`/`fresh.wav`.
The private observer uses actual retail CPU loads at 80072d44 after the load delay, the library
cache at 800a33e0 + 54*voice + 6, and numerical mixer fields from the save schema.
Creating snapshots restarts the SPU thread; the no-reload control and same-process reload agree
at the boundary, but no whole-WAV equivalence for this observer is claimed.

Reproduce with the explicit boot-route `P` from the earlier reproduction block and assigned TMPDIR:

```sh
.venv/bin/python tools/pc/r4_origin.py --out build/pc/r4origin1/live -- $P --until-pass 7600 --timeout 1500
.venv/bin/python tools/pc/r4_origin.py --out build/pc/r4origin1/reload --reload -- $P --until-pass 7600 --timeout 1500
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --alloc-input --state build/pc/r4origin1/live/boundary.state --log build/pc/r4origin1/fresh.log --spu-wav build/pc/r4origin1/fresh.wav --timeout 240
```

Consequence: record the reference continuously from boot through the phrase, or retain the live
process through the comparison window. A later loaded start alone cannot be presumed sufficient:
held voices may never refresh to a nonzero register before being reused. Do not force native ENVX
to zero. No production/tolerance change and no behavioral scratch fix were made. No new S20
estimate is claimed: the live diagnostic did not record a comparison WAV, and the fresh-load WAV
reproduces the artifact. A clean live reference plus the fixed 228–238 s and first-KON+10 s
comparisons followed in the next study. The historical option-a counts were 15/122 and 114/166 respectively.
The study left the separate KON/EON phase and two-vblank questions open.

## R4a continuous live reference (m7-r4live1)

Record from boot through the jingle. Use the 21-input game-over route
`P` from [the KON-to-EON reproduction](#scratch-diagnostic-and-windows), the SCPH-7001 BIOS,
and `make redux` (pinned Redux `6a5223a169b6fff6001128f505c5906f586a424d` with patches 0001–0007).
`--s20-reference` starts the 44,100 Hz tap when the open SPU first synchronizes to the CPU clock
and sets `MML_REDUX_SPU_TERMINAL_READBACK=1` for patch 0007. The command prints the flag state
and records it as `s20_reference.terminal_readback` in `--out/libsnd.json`. The same record holds
`wav`, the published WAV path relative to the checkout root, and `wav_sha256`, its SHA-256 digest.
For a stock comparison, add `--stock-redux` and use a fresh output directory. The dummy SDL sink discards host
playback. The parts, wet and register-store outputs identify the first key group and its EON
writes. `--reads` records the CPU loads around the former state boundary at vsync 14580.

With `TMPDIR` set to the assigned scratch root, choose a fresh ignored output directory:

```sh
D="$PWD/build/pc/s20-reference"
mkdir -p "$D"
SDL_AUDIODRIVER=dummy MML_REDUX_SPU_STORES=1 \
  MML_REDUX_SPU_WAV="$D/redux.wav" MML_REDUX_SPU_PARTS="$D/redux.parts" MML_REDUX_SPU_WET="$D/redux.wet" \
  .venv/bin/python tools/pc/redux_libsnd.py $P --s20-reference --bios bin/pcsx-redux/Scph7001.bin \
  --until-pass 7600 --reads 14579-14675 --timeout 1500 \
  --out "$D/redux-live" --log "$D/redux-live.log"
make pc
.venv/bin/python tools/pc/r4_alloc_input.py --build "$D/native-trace"
.venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7600 --program build/pc/pc_game \
  --log "$D/native.log" --trace-state -- --trace-sound --audio-wav "$D/native.wav"
MML_R4_EON_TRACE=1 .venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7600 \
  --program "$D/native-trace/pc_game" --log "$D/native-trace.log" --trace-state -- \
  --trace-sound --audio-wav "$D/native-trace.wav"
cmp "$D/native.wav" "$D/native-trace.wav"
```

Select the game-over SEP start from the `SsSepPlay(0, 0, 1, 1)` at main state 9, step 3,
window `0x13`. The first 0/0 note group must have the opening channel/program/key signature
(1/1/36, 1/1/48, 2/2/55), including the matching tones and velocities. Use the first queued
`hist-kon` with that note tick and exactly those voices. The comparison rejects an incomplete
or mismatched opening. Use the trace from the same native run:

```sh
.venv/bin/python tools/pc/wet_compare.py --redux "$D/redux.wav" --redux-json "$D/redux-live/libsnd.json" \
  --native "$D/native-trace.wav" --jingle-trace "$D/native-trace.log" --require
```

The selected sample is 9,827,533 at native vblank 13371. The diagnostic window is
`[9827533, 10268533)`. The uninstrumented and traced native WAVs are byte-identical. Production
uses the voice's first-frame EON latch (option a) with the existing floor, alignment and tolerances.
The comparator defaults to the [R-Q5 cadence correction](#s20-reference-cadence-m7-s20scale1) after verifying
the original WAV. Use `--no-cadence-scale` to reproduce the original reference timing.

In the historical unscaled measurement below the live tap completed 12,399,059 stereo frames. At the former state boundary, Redux vsync 14580,
the retail CPU read `0x7fff` at both `0x1f801c6c` (voice 6 ENVX) and `0x1f801c8c` (voice 8 ENVX).
The first Redux jingle key is sample 10,949,145, and the following 441,000 frames have zero CD
contribution on both channels.

| Native window (option a) | Redux aligned start | Correlation | RMS within ±1 dB | Below floor on both | Bands L | Bands R | Result |
|---|---|---|---|---|---|---|---|
| First KON + 10 s (S20) | 248.280 s | 0.994 | 149/166 | 34 | 21/21 | 21/21 | FAIL |
| 228–238 s (diagnostic) | 253.430 s | 0.990 | 83/93 | 107 | 21/21 | 21/21 | FAIL |

The first RMS miss in the anchored window is L at +2.8 s (−17.10 native, −18.27 Redux, in dBFS).
It also includes one native tail at −59.03 dBFS where Redux is below the floor.
In this capture the first jingle group (voices 0–2) agrees in note fields, low KON
mask `0x0007`, and first-frame EON `0x006b87`. The next group (voices 3/4, low KON `0x0018`)
keys on 747 samples after the first group in Redux and 735 samples after it in native. Both use
first-frame EON `0x006b9f`. A later chord has the first voice assignment difference in the phrase:
low KON `0x5800` (voices 11/12/14) in Redux and `0x4880` (voices 7/11/14) in native. Its first-frame
EON is `0x007fff` on both.

### R4a opening KON timing and allocator (m7-r4sched1)

Both opening note groups dispatch on consecutive sequencer ticks. At Redux vsyncs 14899 and
14900, sequencer entry is 14,723 CPU cycles after the vblank callback both times. The low KON
store (`0x1f801d88`, instruction `0x8006a828`) is then 8,062 and 17,696 cycles after entry.
The 564,390-cycle vblank interval maps to 735 audio frames. Adding the 9,634-cycle increase
inside the sequencer tick puts the stores 747 frames apart. The stores are in passes 6613 and 6614.
Native flushes at the virtual vblank boundary, 735 samples apart. This measures the missing
CPU-subtick timing. Both EON writes still precede the first rendered sample after their KON,
with values `0x006b87` and `0x006b9f`.

A private native run delayed only the second KON by 12 samples, keeping its first-frame send
at `0x006b9f`. The first-KON window and S20 tolerances stayed in force.

| Native run | RMS within ±1 dB | Bands L | Bands R | S20 |
|---|---|---|---|---|
| Control | 149/166 | 21/21 | 21/21 | FAIL |
| Second KON delayed by 12 samples | 164/166 | 21/21 | 21/21 | FAIL |

At the first allocation split, the retail CPU reads ENVX as 32767/0/0 for voices 7/11/12
at Redux vsync 15019. Native sees all three at zero at vblank 13491. Voice 7 has ended in
both mixers (ENDX set, mixer ENVX zero) and is still sequence-owned. Voices 11 and 12 have
just keyed on. Both allocators take free voice 14. Native then steals the older zero-ENVX
voice 7 followed by 11. Redux takes 11 followed by 12, most likely because its CPU-facing
ENVX reconstruction advances the ADSR from KON and KOFF without an ADPCM terminal event.
The console result below confirms the zero readback for the synthetic non-repeating voice.
No KOFF targets these three voices from their respective KONs through the split.

### R4a terminal ENVX readback (m7-r4envx1 r1)

The standalone guest in `tools/trace/r4_envx_end.S` writes two synthetic ADPCM blocks
with flags `0x00` and `0x01`, then keys on voice 0 once at pitch `0x1000`. It reads
ENDX and ENVX with MIPS halfword loads and issues no KOFF. The Lua reader
`redux/r4_envx_end.lua` prints the guest's result table. The run used the CPU-clocked
capture build of Redux based on `6a5223a169b6fff6001128f505c5906f586a424d`.
With `TMPDIR` set to the assigned scratch root, build and run the guest, then
print the CPU mailbox and the voice-0 ENVX column from the CPU-clocked SPU tap.

```sh
.venv/bin/python tools/pc/r4_envx_end.py --redux bin/pcsx-redux/pcsx-redux
```

The RAM runner reports pre-KON ENDX for context. The PASS criteria use pre-KON
ENVX (zero) and count an ENDX set only after a post-KON sample has shown ENDX
clear, regardless of the pre-KON ENDX bit. If ENDX never clears after KON, the
runner reports an inconclusive result.

| Nominal samples after KON | CPU timer ticks | CPU ENDX bit 0 | CPU ENVX | Mixer ENVX at sample offset |
|---:|---:|---:|---:|---:|
| -1 | 65535 (pre-KON marker) | 0 | 0 | 0 |
| 0 | 1 | 0 | 0 | 0 |
| 4 | 385 | 0 | 0 | 0 |
| 8 | 768 | 0 | 28672 | 32767 |
| 12 | 1152 | 0 | 16383 | 16383 |
| 32 | 3073 | 0 | 16383 | 16383 |
| 36 | 3456 | 1 | 16383 | 16383 |
| 56 | 5376 | 1 | 16383 | 16383 |
| 60 | 5760 | 1 | 16383 | 0 |
| 64 | 6145 | 1 | 16383 | 0 |
| 128 | 12288 | 1 | 16383 | 0 |
| 512 | 49152 | 1 | 16383 | 0 at +511 (last captured frame) |

The timer runs at CPU/8, or 96 ticks per SPU sample. The mixer column uses the capture
sample index relative to the logged KON at sample 8212. Its last nonzero envelope and
dry contribution are at +59. CPU polling first sees ENDX set at +36. In Redux
`src/spu/spu.cc`, `decodeNextBlock` sets ENDX on decoding the final block and
`synthesizeVoice` clears the live envelope when it runs out of decoded samples.
`readRegister` in `src/spu/registers.cc` reads `reconstructEnvelope`, which advances
a separate envelope from KON and KOFF and misses the terminal ADPCM event.

- Mednafen's `PS_SPU::RunDecoder` sets the end bit, enters release, and zeros
  the envelope at the non-repeating end for a non-noise voice. `PS_SPU::Read`
  returns that envelope at the voice ENVX offset.
  [Decoder at 740d639](https://github.com/TASEmulators/mednafen/blob/740d63996fc7cebffd39ee253a29ee434965db21/src/psx/spu.cpp#L350-L369),
  [register read](https://github.com/TASEmulators/mednafen/blob/740d63996fc7cebffd39ee253a29ee434965db21/src/psx/spu.cpp#L1130-L1160).
- DuckStation's `SPU::SampleVoice` sets ENDX and calls `Voice::ForceOff` at
  the non-repeating end for a non-noise voice. This zeros the stored ADSR
  volume and turns off the envelope. `SPU::ReadVoiceRegister` advances pending
  samples when needed and returns that stored volume for ENVX.
  [SampleVoice at acde872](https://github.com/stenzek/duckstation/blob/acde872d6399c5b09623961507878905ba1aa18b/src/core/spu.cpp#L2304-L2324),
  [ForceOff](https://github.com/stenzek/duckstation/blob/acde872d6399c5b09623961507878905ba1aa18b/src/core/spu.cpp#L1827-L1837),
  [register read](https://github.com/stenzek/duckstation/blob/acde872d6399c5b09623961507878905ba1aa18b/src/core/spu.cpp#L1265-L1279).
- psx-spx specifies release and ENVX zero for ADPCM flag code 1 (End+Mute).
  Flag code 3 (End+Repeat) also sets ENDX, with playback continuing at the
  repeat address. [ADPCM flag bits](https://psx-spx.consoledev.net/soundprocessingunitspu/#flag-bits-in-2nd-byte-of-adpcm-header).

These sources agree that Redux's CPU ENVX is stale after a non-repeating, non-noise
voice has finished. The disc v3 console result below confirms the zero model
and places the terminal transition on the playback boundary to within the polling interval.

For the S20 replay, `MML_R4_ENVX_FIX=1` enables `redux/r4_envx_fix.lua` in
the libsnd probe. Its Lua execution breakpoint at `0x80072d44` changes the
return value of the allocator's ENVX halfword load at `0x80072d3c`. It uses the
voice index from `a0`, the bank pointer at `0x800908d0` with a 16-byte stride,
and the live SPU state from a synchronized in-memory Redux snapshot. It returns
zero for a nonzero read only if ENDX is set, the ADPCM decoder has stopped,
the voice is off with no noise or KOFF since its last KON, and the live
envelope is already zero. ENDX alone also covers repeat blocks and can
precede mixer exhaustion. The hook runs during vsyncs 14899–15499 of the
same cold-boot route and changes only the CPU register carrying the readback.
All 40 replacements were voice 7 reads of `0x7fff`, one per vsync at 14980–15019.

With `P` set to the same [cold-boot controller route](#scratch-diagnostic-and-windows)
and `TMPDIR` set to the assigned scratch root, replay and compare against the
retained native WAV and its matching allocation trace from r4sched1.

```sh
D="$PWD/build/pc/r4envx1"
mkdir -p "$D"
SDL_AUDIODRIVER=dummy MML_R4_ENVX_FIX=1 MML_REDUX_SPU_LIVE=1 MML_REDUX_SPU_STORES=1 \
  MML_REDUX_SPU_WAV="$D/applied.wav" \
  .venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 \
  --redux bin/pcsx-redux/pcsx-redux --out "$D/applied" --log "$D/applied.log"
.venv/bin/python tools/pc/wet_compare.py --redux "$D/applied.wav" \
  --native build/pc/r4sched1/native.wav --jingle-trace build/pc/r4sched1/native.log --require
```

The first jingle KON still lands at Redux sample 10949145. The second KON
remains at +747 in Redux and +735 in native. Corrected readback first changes
voice allocation at Redux +88186, where Redux keys on `0x1880` and native
keys on `0x3800` at +88200. Stock Redux also used `0x3800` there. At the
previously identified split, Redux +88934 now keys on `0x6080` and native
+88935 keys on `0x4880`. Voice 7 is eligible again and the earlier decision
has changed the subsequent allocation. This correction alone does not make
the two allocation sequences agree.

At exact first-KON alignment the first native/corrected PCM difference is at
+29 samples, native `(−3, −2)` against Redux `(−2, −2)` in signed left/right
samples. Stock and corrected Redux agree through +88922 and first differ at
+88923. The correction leaves the opening PCM difference in place.

The `wet_compare.py --jingle-trace ... --require` check uses native samples
`[9827533, 10268533)` and aligns the Redux envelope to 248.280 s. It uses the
same S20 tolerances as the stock run.

| Redux readback | Correlation | RMS within ±1 dB | Below floor on both | Bands L | Bands R | S20 |
|---|---|---|---|---|---|---|
| Stock | 0.994 | 149/166 | 34 | 21/21 | 21/21 | FAIL |
| Terminal readback zeroed | 0.994 | 151/166 | 34 | 21/21 | 21/21 | FAIL |

The corrected RMS errors span −1.18 to +1.50 dB. One native tail at
−59.03 dBFS fell below the floor in this Redux comparison.

### R-Q3 answer from disc v3 (m7-r4hwenvx1 r1)

**ANSWERED.** On 2026-11-28 the US SCPH-7001 ran disc v3 at
`0174eb850ad3b729cc4c13e4e5755b4f7b7aabde` and wrote a save layout 2 export.
After the upload, SPUCNT was `0xc010`, SPUSTAT was `0x0010`, and the
32-byte SPU RAM readback matched both synthetic blocks. Stock CPU-clocked
Redux also passed the RAM readback on a cold boot of disc v3 and reported
the same SPUCNT and SPUSTAT. The timer counts and CPU register reads follow.

| Offset (samples) | Console ticks | Console ENDX | Console ENVX | Stock Redux ticks | Stock Redux ENDX | Stock Redux ENVX |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| -1 | 4294967295 | 1 | `0x0000` | 4294967295 | 1 | `0x0000` |
| +0 | 1 | 1 | `0x0000` | 1 | 0 | `0x0000` |
| +4 | 384 | 0 | `0x7fff` | 385 | 0 | `0x0000` |
| +8 | 768 | 0 | `0x3fff` | 769 | 0 | `0x7000` |
| +12 | 1152 | 0 | `0x3fff` | 1152 | 0 | `0x3fff` |
| +16 | 1537 | 0 | `0x3fff` | 1536 | 0 | `0x3fff` |
| +20 | 1921 | 0 | `0x3fff` | 1920 | 0 | `0x3fff` |
| +24 | 2304 | 0 | `0x3fff` | 2304 | 0 | `0x3fff` |
| +28 | 2688 | 0 | `0x3fff` | 2689 | 0 | `0x3fff` |
| +32 | 3072 | 0 | `0x3fff` | 3073 | 1 | `0x3fff` |
| +36 | 3456 | 0 | `0x3fff` | 3456 | 1 | `0x3fff` |
| +40 | 3840 | 0 | `0x3fff` | 3840 | 1 | `0x3fff` |
| +44 | 4224 | 0 | `0x3fff` | 4224 | 1 | `0x3fff` |
| +48 | 4608 | 0 | `0x3fff` | 4608 | 1 | `0x3fff` |
| +52 | 4992 | 0 | `0x3fff` | 4993 | 1 | `0x3fff` |
| +56 | 5377 | 0 | `0x3fff` | 5377 | 1 | `0x3fff` |
| +60 | 5761 | 1 | `0x0000` | 5761 | 1 | `0x3fff` |
| +64 | 6144 | 1 | `0x0000` | 6144 | 1 | `0x3fff` |
| +68 | 6528 | 1 | `0x0000` | 6528 | 1 | `0x3fff` |
| +72 | 6912 | 1 | `0x0000` | 6912 | 1 | `0x3fff` |
| +76 | 7296 | 1 | `0x0000` | 7296 | 1 | `0x3fff` |
| +80 | 7680 | 1 | `0x0000` | 7681 | 1 | `0x3fff` |
| +84 | 8064 | 1 | `0x0000` | 8065 | 1 | `0x3fff` |
| +88 | 8448 | 1 | `0x0000` | 8448 | 1 | `0x3fff` |
| +92 | 8832 | 1 | `0x0000` | 8832 | 1 | `0x3fff` |
| +96 | 9217 | 1 | `0x0000` | 9216 | 1 | `0x3fff` |
| +100 | 9601 | 1 | `0x0000` | 9600 | 1 | `0x3fff` |
| +104 | 9984 | 1 | `0x0000` | 9985 | 1 | `0x3fff` |
| +108 | 10368 | 1 | `0x0000` | 10369 | 1 | `0x3fff` |
| +112 | 10752 | 1 | `0x0000` | 10753 | 1 | `0x3fff` |
| +116 | 11136 | 1 | `0x0000` | 11136 | 1 | `0x3fff` |
| +120 | 11520 | 1 | `0x0000` | 11520 | 1 | `0x3fff` |
| +124 | 11904 | 1 | `0x0000` | 11904 | 1 | `0x3fff` |
| +128 | 12288 | 1 | `0x0000` | 12288 | 1 | `0x3fff` |
| +256 | 24576 | 1 | `0x0000` | 24577 | 1 | `0x3fff` |
| +512 | 49152 | 1 | `0x0000` | 49152 | 1 | `0x3fff` |
| +768 | 73728 | 1 | `0x0000` | 73728 | 1 | `0x3fff` |
| +1024 | 98304 | 1 | `0x0000` | 98304 | 1 | `0x3fff` |
| +1280 | 122880 | 1 | `0x0000` | 122881 | 1 | `0x3fff` |
| +1536 | 147456 | 1 | `0x0000` | 147457 | 1 | `0x3fff` |
| +1792 | 172032 | 1 | `0x0000` | 172032 | 1 | `0x3fff` |
| +2048 | 196608 | 1 | `0x0000` | 196608 | 1 | `0x3fff` |

At pitch `0x1000`, the two 16-byte ADPCM blocks each play 28 samples.
The console still reads ENDX 0 and ENVX `0x3fff` at +56, then reads ENDX 1
and ENVX zero at +60 and through +2048. The decoder identifies the zero
model described by Mednafen, DuckStation and psx-spx. The 4-sample grid
bounds both transitions to (+56, +60]. It cannot resolve their order within
that interval, the exact SPU tick, or the CPU-to-SPU phase at key-on.

The earlier standalone Redux RAM probe first read ENDX 1 at +36 while its
mixer first went silent at +60. That is a 24-sample difference on its grid,
consistent with a flag latched at the start of decoding the last 28-sample
block. Stock Redux cold boot of disc v3 first read ENDX 1 at +32. Both stock
runs kept the CPU ENVX read at `0x3fff` after the mixer reached zero.

With local patch 0007 enabled by `MML_REDUX_SPU_TERMINAL_READBACK=1` in the CPU-clocked capture, disc v3 read
ENDX 0 and ENVX `0x3fff` at +56, then ENDX 1 and ENVX zero from +60 through
+2048. Startup remains different. Redux clears ENDX by the +0 poll and
reads ENVX zero at +4, `0x7fff` at +8 and `0x3fff` at +12. The console
still reads ENDX 1 at +0 and reaches the attack peak at +4.

The paired S20 replays used the same CPU-clocked interpreter build, SCPH-7001 BIOS
and controller route. Both aligned at Redux 248.280 s and passed 21/21 bands per
channel. The tip native WAV passed 149/166 active RMS channel-windows against
stock Redux and 151/166 with patch 0007 enabled. The private +12-sample
second-KON delay control passed 164/166 against either reference. All four rows failed the S20 diagnostic.

| KON group | Stock Redux | Corrected Redux | Tip native |
| --- | --- | --- | --- |
| 8 | `0x3800` | `0x1880` | `0x3800` |
| 9 | `0x5800` | `0x6080` | `0x4880` |

The tip native S20 WAV matched the r4sched1 WAV byte for byte. The 38 jingle keys
use ADSR1/ADSR2 `0xafff/0x5fce` (34 keys) and `0x80ff/0x5fcd` (four).
Both pairs select sustain level 15, decay shift 15 and a sustain rate that holds
the level. The added decay tick only advances the counter by `0x0800`, below
the `0x8000` needed for a level change. Then the voice enters sustain at the
same level as before. The other voices on the retained route also use decay
shift 15 and the same held sustain rate, so the phase correction leaves their
rendered envelopes identical as well.

### R-Q3 on a console with a USB memory card adapter

Earlier on 2026-11-28, the US SCPH-7001 ran diagnostic disc v2 (r4card2)
with a known-good card. It went blue to green and verified the card save.
The export produced these rows.

| Offset (samples) | Timer ticks | ENDX bit 0 | ENVX |
| ---: | ---: | ---: | ---: |
| -1 | 65535 (pre-KON sentinel) | 1 | `0x0000` |
| +0 | 1 | 1 | `0x0000` |
| +4 | 384 | 0 | `0x7fff` |
| +8 | 768 | 0 | `0x3fff` |
| +12 | 1153 | 0 | `0x3fff` |
| +36 | 3456 | 0 | `0x3fff` |
| +48 | 4609 | 0 | `0x3fff` |
| +60 | 5760 | 0 | `0x3fff` |
| +84 | 8065 | 0 | `0x3fff` |
| +120 | 11521 | 0 | `0x3fff` |
| +128 | 12288 | 0 | `0x3fff` |
| +512 | 49152 | 0 | `0x3fff` |

The intervening four-sample rows from +8 to +128 also had ENDX 0 and
ENVX `0x3fff`. Their tick counts were 96 per sample except for the
one-tick differences shown above. In the standalone Redux run, ENDX was
zero at +0 and set at +36, with mixer silence from +60. The user heard a
repeating sound on earlier console runs. The save layout 1 export from disc v2 shows that ENDX never
set again in the sampled window. One possible cause is playback of older
SPU RAM data at `0x2000`. Testing the upload hypothesis and measuring
terminal ENVX require the RAM readback and longer window from disc v3.
The disc v3 run above verified the upload and settled R-Q3.

Disc v2 wrote `0x0004` to `1F801DACh`, the documented 512 KiB
configuration, and set the transfer address correctly in eight-byte units.
It waited a fixed interval after writing Stop and filled the FIFO with
SPUCNT disabled. It then enabled the SPU and requested Manual Write in
one write, polled SPUSTAT with a combined `0x0430` mask, and proceeded
after writing Stop without checking that Stop took effect. The combined
mask checks bits 4–5 and the correct busy bit 10, but does not establish
the mode and busy conditions in separate waits. The FIFO-before-Manual
Write ordering is itself the documented ordering.

Disc v3 enables the SPU in Stop mode and polls SPUSTAT before setting the
address. It fills the FIFO in Stop, selects Manual Write, polls the
delayed mode mirror, then waits for busy to clear. It saves SPUCNT and
SPUSTAT at that point. After Stop takes effect, it reloads the start
address and selects DMA Read. DMA4 reads one 16-word block with the
documented stable DEV4 timing. The first 32 bytes are the two ADPCM
blocks. The guest compares those bytes with the intended upload before
KON and saves both the bytes and the match flag. DuckStation models a
timed FIFO and Mednafen models DMA reads as sequential little-endian
halfwords at the transfer cursor. Their models are cross-checks for the
registers and data path. The hardware sequence follows psx-spx.
[SPU status and memory access](https://psx-spx.consoledev.net/soundprocessingunitspu/#spu-memory-access)
[DuckStation SPU](https://github.com/stenzek/duckstation/blob/master/src/core/spu.cpp)
[Mednafen SPU](https://github.com/TASEmulators/mednafen/blob/master/src/psx/spu.cpp#L3577)

Disc v3 writes save layout 2. The checksum covers the 42 rows
and upload diagnostics. After the four-sample rows through +128, the
guest takes a row every 256 samples from +256 through +2048. Rows
store 32-bit elapsed ticks. The guest reconstructs them from Timer 2's
16-bit counter using successive targets less than half a wrap apart.
The decoder also reads the 35-row save layout 1 used by discs v1 and v2.

A cold boot of disc v3 in CPU-clocked Redux with an SCPH-7001 BIOS reached
green. The save reported SPUCNT `0xc010`, SPUSTAT `0x0010`, and an
exact 32-byte `MATCH`. The first set ENDX row after it cleared was at
+32, compared with +36 for the standalone probe. The terminal CPU ENVX
was `0x3fff` at both +512 and +2048. The full table is printed by
`decode`; selected rows are below.

| Offset (samples) | Timer ticks | ENDX bit 0 | ENVX |
| ---: | ---: | ---: | ---: |
| -1 | 4294967295 (pre-KON sentinel) | 1 | `0x0000` |
| +0 | 1 | 0 | `0x0000` |
| +4 | 385 | 0 | `0x0000` |
| +8 | 769 | 0 | `0x7000` |
| +12 | 1152 | 0 | `0x3fff` |
| +28 | 2689 | 0 | `0x3fff` |
| +32 | 3073 | 1 | `0x3fff` |
| +512 | 49152 | 1 | `0x3fff` |
| +2048 | 196608 | 1 | `0x3fff` |

1. From the checkout, run `make tools` to install `bin/mkpsxiso` and
   `make extract` to extract your own NTSC-U disc. Then run
   `.venv/bin/python tools/pc/r4_envx_card.py build`. Open
   `build/r4-envx-card/r4-envx-card.cue` in a burner that supports raw BIN/CUE.
   Keep the `.bin` beside it and burn at a low speed onto a write-once CD-R.
   Use a console that already boots CD-Rs.
2. Use your USB adapter to back up the entire card. The test may reuse a
   block from a save you deleted earlier. The full backup keeps that data.
   Put the card directly in slot 1 with at least one free block and leave
   slot 2 empty. If the card still holds the earlier test save, export it
   first and remove that save in the console's card manager before booting
   v3. The BIOS can update a reserved test sector on cards it initializes.
   Leave the card inserted while the disc is running. The test creates
   `MMLR4ENVX`, titled **MML R4 ENVX TEST** in the console's card manager.
3. Boot the disc. Blue means the test is running. Give it up to 30 seconds after
   blue appears. When the screen turns green, the test has read back and
   verified its save. If the screen is still blue after 30 seconds, power off
   and report "stuck blue". If it shows blocks, take a photo before powering
   off or write down all 16 blocks in each visible row. Always power off
   before removing the card.

   Read each row left to right, white as 1 and black as 0, with the most
   significant bit first. The grey borders mark the blocks. The gap in the
   middle divides the bytes. In the top row the left byte is the step and
   the right byte is its value. If a lower row appears, all 16 bits form the
   raw sector number, starting at zero. For example, `00000010 00010001`
   on top and 16 black blocks below means step `0x02`, status `0x11`, sector 0.
   Use the blocks if the TV makes the background colours look alike.

   | Step | Failed check | Right byte (low 8 bits) | Background |
   | --- | --- | --- | --- |
   | `0x01` | Raw read request rejected | `_card_read` return | Magenta |
   | `0x02` | Raw read did not finish ready | `_card_wait` status. The spec lists `0x11` for timeout and `0x21` for general failure. | Magenta |
   | `0x03` | BIOS NEW event seen after raw read | `_card_wait` status, including `0x01` (ready) | Magenta |
   | `0x04` | Sector checksum failed | XOR of all 128 bytes, expected 0 | Magenta |
   | `0x05` | Invalid card header | First byte read from the card header | Magenta |
   | `0x06` | Invalid directory entry status | Entry status | Magenta |
   | `0x07` | Invalid directory link | Stored link | Magenta |
   | `0x08` | Test save already present | Sector containing the entry | Pink |
   | `0x09` | Broken-sector remapping present | First byte of the mapped sector field | Magenta |
   | `0x0a` | Allocated entry links to a free block | Bitmap of overlapping blocks, truncated to 8 bits | Magenta |
   | `0x0b` | Card full | Free block bitmap, always 0 here | Red |
   | `0x0c` | Create-only open failed | BIOS `open` return | Magenta |
   | `0x0d` | Close after write failed | BIOS `close` return | Purple |
   | `0x0e` | Wrong write length | BIOS `write` return | Purple |
   | `0x0f` | Read-only open failed | BIOS `open` return | Purple |
   | `0x10` | Close after read failed | BIOS `close` return | Purple |
   | `0x11` | Wrong read length | BIOS `read` return | Purple |
   | `0x12` | Read-back differs from save buffer | Byte offset of the first mismatched 4-byte word | Purple |
   | `0x13` | BIOS NEW event could not be opened | `OpenEvent` return (`0xff` for -1) | Magenta |
   | `0x14` | SPU transfer timed out | Phase 1 initial Stop, 2 Manual Write mode, 3 write busy, 4 Stop before read, 5 DMA Read mode, 6 DMA4 completion, 7 final Stop | Magenta |

   After insertion or power-on, the card can keep flag bit 3 set until a
   write. The read-only preflight calls `_new_card` before each raw read to
   allow that read. The call has no return value. After each wait, the
   guest checks for the low-level NEW event separately from the returned
   status. Step `0x03` was added in r4card2 and stops even on ready
   status. It shows that NEW was seen despite the `_new_card` call.
   A purple result means the new save may be incomplete.
   [BIOS card calls](https://psx-spx.consoledev.net/dev/ps1/kernelbios/memory-card-functions/)
   [BIOS events](https://psx-spx.consoledev.net/dev/ps1/kernelbios/event-summary/)
   [Card FLAG byte](https://psx-spx.consoledev.net/ps1/sio/controllersandmemorycards/memory-card-read-write-commands/)

4. Read the card with the adapter. From the checkout, run
   `.venv/bin/python tools/pc/r4_envx_card.py decode PATH-TO-EXPORT`. Send the
   printed SPUCNT, SPUSTAT, RAM readback, table and verdict to the
   orchestrator with your console model
   (`SCPH-xxxx`), region, and BIOS version if you know it. If the command says
   the format is unknown, keep your backup and ask the orchestrator how to
   share the export.

   If you just want to send the card file, send the adapter's export as is
   and the orchestrator will run the decoder. A v3 save with `MISMATCH`
   still contains the timing rows, but the decoder marks the ENVX result
   inconclusive. Green confirms the card write and verification.

For an emulator control, `r4_envx_card.py build --bad-upload` builds a
separate BIN/CUE under `build/r4-envx-card-bad-upload/`. It changes one
ADPCM halfword before transfer so the upload must decode as `MISMATCH`.

The decoder recognizes a raw 128 KiB card by its `MC` header, a DexDrive GME
card by `123-456-STD` and a 3904-byte wrapper, and a Virtual Game Station
card by `VgsM` and a 64-byte wrapper. For single saves it accepts a one-block
MCS directory and title frame, or a PS1 PSV header and its one-block data.
File extensions are optional. The decoder prints data from the test save only.
[PS1 memory card and export formats](https://psx-spx.consoledev.net/controllersandmemorycards/#memory-card-data-format)
[PS1 PSV layout](https://playstationdev.wiki/ps3/PS1_Savedata)

### R4a CPU-subtick model study (m7-r4subtick1)

The retail sequencer's KON is 27–42 samples into the vblank on the measured
jingle. A voice-attribute refresh accounts for most of that span. The private
native model reproduces the difference between the first two groups to one
sample. The diagnostic still failed in that trial, and the scheduling change reached beyond the jingle.

The vblank and sequencer clocks below come from an interpreter cold boot on
the r4sched1 route with the store-clock Redux build. The WAV matched r4live1
byte for byte (12,399,059 stereo frames). The saved-state run with
`r4_play.py` and `r4_kon_gap.py` reproduced the r4kongap1 WAV and all 44
key-ons. The cold-boot and replay keys agree in voice and in start address,
pitch, ADSR1/2 and L/R volumes. The latter fields pair the cold-boot notes to
the native control, even where voice assignment differs. Timing uses the
cold boot throughout. Loading the saved state under dynarec gives a different
CPU phase, including a 121-cycle KON-to-EON gap where the cold boot gives 130.

Each Redux store cell gives **cycles from that vblank / cycles from
`SsSeqCalledTbyT` entry / completed sample offset**. Subtract the completed
sample at vblank from the completed sample at the store, using
`floor((cycle − 2216) / 768)` at both endpoints. Native offsets use the
recorded mixer sample minus `583 + (native_vblank − 1) × 735`. The last two
columns give native offsets and Redux-minus-native differences in **KON /
KOFF / EON** order. Repeated cells are one shared bus write for the chord.
For the 38 jingle notes the table gives low KOFF and EON. Their paired high
stores are respectively +3 and +7 cycles and land on the same implied
sample as the low stores in every row. All jingle KON bits are low. Redux
emits the KOFF pair with a zero mask in some ticks. Native elides zero-mask
KOFF calls, and paired nonzero masks can differ where allocation differs.

The last six keys are direct menu tones (high KON). Their enclosing
vblank's sequencer KOFF writes are zero-mask and independent of the tone
(`19713/4990/26` low and `19716/4993/26` high for all six).
There is no paired KOFF or EON on the direct path. For context the table gives
the next timer tick's EON high store (`+1V`), measured from that next
vblank and its sequencer entry. The corresponding low store is
`19933/5210/26` for all six. The native timer's writes are independent of the
menu KON as well.

| Redux vblank | Voice Redux → native | Redux KON | Redux KOFF | Redux EON | Native samples | Difference |
|---:|:---:|---:|---:|---:|---:|---:|
| 14899 | 0 → 0 | 22785/8062/30 | 22695/7972/30 | 22915/8192/30 | 0/–/0 | 30/–/30 |
| 14899 | 1 → 1 | 22785/8062/30 | 22695/7972/30 | 22915/8192/30 | 0/–/0 | 30/–/30 |
| 14899 | 2 → 2 | 22785/8062/30 | 22695/7972/30 | 22915/8192/30 | 0/–/0 | 30/–/30 |
| 14900 | 3 → 3 | 32419/17696/42 | 32329/17606/42 | 32549/17826/42 | 0/–/0 | 42/–/42 |
| 14900 | 4 → 4 | 32419/17696/42 | 32329/17606/42 | 32549/17826/42 | 0/–/0 | 42/–/42 |
| 14905 | 5 → 5 | 20592/5869/27 | 20502/5779/27 | 20722/5999/27 | 0/0/0 | 27/27/27 |
| 14910 | 6 → 6 | 32129/17406/42 | 32039/17316/42 | 32259/17536/42 | 0/0/0 | 42/42/42 |
| 14916 | 7 → 7 | 32088/17365/42 | 31998/17275/42 | 32218/17495/42 | 0/0/0 | 42/42/42 |
| 14968 | 2 → 2 | 32504/17781/42 | 32414/17691/42 | 32634/17911/42 | 0/–/0 | 42/–/42 |
| 14968 | 5 → 5 | 32504/17781/42 | 32414/17691/42 | 32634/17911/42 | 0/–/0 | 42/–/42 |
| 14968 | 6 → 6 | 32504/17781/42 | 32414/17691/42 | 32634/17911/42 | 0/–/0 | 42/–/42 |
| 14969 | 8 → 8 | 22457/7734/30 | 22367/7644/30 | 22587/7864/30 | 0/–/0 | 30/–/30 |
| 14969 | 9 → 9 | 22457/7734/30 | 22367/7644/30 | 22587/7864/30 | 0/–/0 | 30/–/30 |
| 14969 | 10 → 10 | 22457/7734/30 | 22367/7644/30 | 22587/7864/30 | 0/–/0 | 30/–/30 |
| 15019 | 11 → 11 | 22334/7611/29 | 22244/7521/29 | 22464/7741/29 | 0/0/0 | 29/29/29 |
| 15019 | 12 → 12 | 22334/7611/29 | 22244/7521/29 | 22464/7741/29 | 0/0/0 | 29/29/29 |
| 15019 | 13 → 13 | 22334/7611/29 | 22244/7521/29 | 22464/7741/29 | 0/0/0 | 29/29/29 |
| 15020 | 11 → 7 | 32175/17452/42 | 32085/17362/42 | 32305/17582/42 | 0/0/0 | 42/42/42 |
| 15020 | 12 → 11 | 32175/17452/42 | 32085/17362/42 | 32305/17582/42 | 0/0/0 | 42/42/42 |
| 15020 | 14 → 14 | 32175/17452/42 | 32085/17362/42 | 32305/17582/42 | 0/0/0 | 42/42/42 |
| 15070 | 2 → 2 | 32280/17557/42 | 32190/17467/42 | 32410/17687/42 | 0/0/0 | 42/42/42 |
| 15070 | 5 → 5 | 32280/17557/42 | 32190/17467/42 | 32410/17687/42 | 0/0/0 | 42/42/42 |
| 15070 | 6 → 6 | 32280/17557/42 | 32190/17467/42 | 32410/17687/42 | 0/0/0 | 42/42/42 |
| 15072 | 8 → 8 | 32217/17494/42 | 32127/17404/42 | 32347/17624/43 | 0/0/0 | 42/42/43 |
| 15072 | 9 → 9 | 32217/17494/42 | 32127/17404/42 | 32347/17624/43 | 0/0/0 | 42/42/43 |
| 15072 | 10 → 10 | 32217/17494/42 | 32127/17404/42 | 32347/17624/43 | 0/0/0 | 42/42/43 |
| 15122 | 1 → 1 | 32301/17578/42 | 32211/17488/42 | 32431/17708/42 | 0/0/0 | 42/42/42 |
| 15122 | 4 → 4 | 32301/17578/42 | 32211/17488/42 | 32431/17708/42 | 0/0/0 | 42/42/42 |
| 15122 | 7 → 7 | 32301/17578/42 | 32211/17488/42 | 32431/17708/42 | 0/0/0 | 42/42/42 |
| 15123 | 11 → 11 | 22314/7591/29 | 22224/7501/29 | 22444/7721/29 | 0/0/0 | 29/29/29 |
| 15123 | 12 → 12 | 22314/7591/29 | 22224/7501/29 | 22444/7721/29 | 0/0/0 | 29/29/29 |
| 15123 | 13 → 13 | 22314/7591/29 | 22224/7501/29 | 22444/7721/29 | 0/0/0 | 29/29/29 |
| 15173 | 5 → 5 | 22355/7632/29 | 22265/7542/29 | 22485/7762/29 | 0/0/0 | 29/29/29 |
| 15173 | 6 → 6 | 22355/7632/29 | 22265/7542/29 | 22485/7762/29 | 0/0/0 | 29/29/29 |
| 15173 | 9 → 9 | 22355/7632/29 | 22265/7542/29 | 22485/7762/29 | 0/0/0 | 29/29/29 |
| 15175 | 5 → 5 | 22272/7549/29 | 22182/7459/29 | 22402/7679/30 | 0/0/0 | 29/29/30 |
| 15175 | 10 → 10 | 22272/7549/29 | 22182/7459/29 | 22402/7679/30 | 0/0/0 | 29/29/30 |
| 15175 | 14 → 14 | 22272/7549/29 | 22182/7459/29 | 22402/7679/30 | 0/0/0 | 29/29/30 |
| 15579 | 17 → 17 | 305863/–/399 | – | +1V 19940/5217/26 | 597/–/– | −198/–/– |
| 15617 | 17 → 17 | 100283/–/131 | – | +1V 19940/5217/26 | 88/–/– | 43/–/– |
| 15655 | 17 → 17 | 100730/–/131 | – | +1V 19940/5217/26 | 88/–/– | 43/–/– |
| 15693 | 17 → 17 | 100730/–/131 | – | +1V 19940/5217/26 | 88/–/– | 43/–/– |
| 15731 | 17 → 17 | 100730/–/131 | – | +1V 19940/5217/26 | 88/–/– | 43/–/– |
| 15779 | 17 → 17 | 100968/–/131 | – | +1V 19940/5217/26 | 88/–/– | 43/–/– |

**Path costs.** Entry was 14,723 cycles after vblank in all 15 jingle groups.
The voice sweep beginning at `0x800725e0` samples ENVX and updates history
before walking the dirty slots. Its branches account for some residual
variation. The attribute call at `0x80072940` uses mask `0x60093` for a new
note and mask `3` for a volume-only update. Two adjacent full calls are
1,098 cycles apart and two adjacent volume calls 911 apart. With no
volume refresh, the first full call moves 84 cycles per preceding clean
slot (174, 594 and 846 cycles into the sweep for slots 0, 5 and 8).
Subtracting that scan cost gives increments of 1,014 and 827 cycles.
Vblank 14899 has three full calls and no volume-only calls. Vblank 14900
has two full calls and thirteen volume-only calls. KON then follows KOFF
low by 90 cycles. EON low follows KON by 130 cycles. Rounding EON and
KON separately can move EON across a sample boundary, as at 15175.

**Models.** Fit the median residual in cycles with one jingle store group
held out at a time. Convert predictions to the nearest sample with
`floor((cycles + 384) / 768)`. Each note counts once in the error figures,
so a chord shares its prediction and contributes once per note. For all
three candidates the six menu offsets use the existing direct native
timing. That path needs a model of the caller's scheduling. The first
menu tone alone costs 198 samples of error.

| KON model | Fit with all jingle groups | 38 jingle max / mean absolute samples | All 44 max / mean absolute samples | Per-title data |
|---|---|---:|---:|---|
| One constant | 32,088 cycles from vblank | 15 / 9.39 | 198 / 17.50 | Offset fitted here |
| Entry plus full attributes | 14,723 + 14,410 + 1,014 × new notes | 13 / 9.58 | 198 / 17.66 | Entry and intercept fitted here, attribute cost from retail path |
| Entry plus full and volume attributes | 14,723 + 4,612 + 1,014 × new notes + 827 × volume-only slots | 1 / 0.18 | 198 / 9.55 | Entry and intercept fitted here, attribute costs from retail path |

The full fit predicts `max(reserved voices − new notes, 0)` volume-only
slots when a track-volume setter has marked the tick dirty, zero otherwise.
That classification agreed with the probed path for all 15 groups (15
reserved voices in this run). The prototype uses the current reserve count
and the KON mask's population count. There are no score, asset or route
lookups. The constants cover this NTSC-U build. Timing on another build
or title needs new evidence.

**Private mixer trial.** The sequencer still updates its logical key
shadow at the old tick boundary. The mixer applies KOFF and KON at the
nearest modeled sample, with KOFF 90 cycles earlier. The primary trial
writes EON in the same render slot as KON, preserving the first-frame
latch. The phase sensitivity run rounds a single EON pair at KON +130
cycles and keeps the same latch rule. Both cases put EON on the KON
sample for the first two groups. The private queue splits rendering at
the pending writes. Direct key paths retain their native timing. A
conflicting immediate write can force the queue to drain early. None did
on R4a, R4b or R4c. The model covers key/EON writes at sample boundaries.
The dirty voice attributes themselves still reach the native mixer through
the existing calls, and the trial does not reproduce the timing of
individual attribute stores or the EON halves.

The opening native KON samples move from 9827533 and 9828268 (735 apart)
to 9827562 and 9828310 (748 apart). Cold-boot Redux has a gap of 747. The
only comparison window is each native run's first KON through the next
441,000 stereo frames. `wet_compare.py --require` aligns the reference
envelope at 248.280 s and applies the existing S20 floors and tolerances.

| Native run | RMS within ±1 dB | Bands L / R within ±3 dB | Both below floor | Native-only above floor | S20 |
|---|---:|---:|---:|---:|---|
| Observed control | 149/166 | 21/21 / 21/21 | 34 | 1 | FAIL |
| Full cost model | 149/166 | 21/21 / 21/21 | 34 | 1 | FAIL |
| Full cost model, separate EON phase | 149/166 | 21/21 / 21/21 | 34 | 1 | FAIL |

The control's judged errors span −1.18 to +1.54 dB, mean +0.17 dB. Both
model runs span −1.16 to +1.74 dB, mean +0.09 dB. Their above-floor tail
is −58.98 dBFS (control −59.03). The earlier two-note test moved only the
second KON and reached 164/166. The broader model also moves later chords
and does not reproduce that numerical improvement.

| Control | Result with the timing model |
|---|---|
| R4b door XA | Two CD-anchored START presses, 7,300 game passes. The full 10,736,595-frame WAV is byte-identical. Both decode 3,827 XA sectors to 7,715,232 frames and drop no CD frames. Zero queued sequencer writes on the route. |
| R4c stage BGM | Same two START presses and intro skip, 10,200 passes. `SsSepPlay` stays at vblank 8973 and all three rewind vblanks agree (13414, 16486, 19558). The first stage KON moves +28 samples (6614113 → 6614141). With each 90 s clip anchored at its own first BGM KON, 3,915,100 of 3,969,000 stereo frames differ, first at +52,981. XA decode totals agree (2,027 sectors, 4,086,432 frames). |
| R5 live score (S21) | Both runs reach 21,000 passes and deliver all 17 presses. The control PASS has 3/3 aligned rewinds and 4,950/5,059 notes matched on Redux voices. The unmodified comparison FAILs for the trial because the render-time writes report `in=0`; it loses the score groups and their rewind placement. |
| `pc_sndtest` | Control PASS (2,937 checks), trial FAIL (35 of 2,937). Immediate reads after a sequencer tick encounter pre-write voice state, and the logical tick's expected key trace is absent. |
| `pc_sputest` | PASS (8,265 checks) against the existing DSP implementation. |

R4b/R4c are native control comparisons. S22 and the S23 listening check
remain open. The R5 trace failure is observable at the first chord:
sequence KON at vblank 9433 is inside the tick in the control and at the
same vblank outside the tick in the trial.
For diagnosis, a second prototype run with the logical flush probe
produced a byte-identical WAV. Match its 5,872 nonzero logical KON/KOFF
writes one-to-one to the original trial log by vblank, direction and mask.
Restore the originating tick and `in=1` on those lines in a copy of the
log. This recovers all three aligned rewinds and the 4,950/5,059 score
voice figure. The comparison still fails because two listed voice
differences no longer occur, first at play 1 tick 7705. No score or fixture
expectation was changed.

Set `P` to the full press list in [Game-over jingle](pc-port/libsnd-libspu-stubs.md#game-over-jingle-d9-s13),
`R` to the absolute path of the store-tap Redux executable from `make redux`,
and `TMPDIR` to the assigned scratch directory. Prepare the pre-jingle
state with the [R4a save command](#r4a-jingle-s20-state-14580). With
`MML_R4_SUBTICK=1`, `redux/libsnd_probe.lua` and `redux/r4_play.lua` load
`redux/r4_subtick_clock.lua` to record vblank, sequencer entry and both
KOFF instruction clocks. The replay also records sweep, history, dirty,
attribute and flush clocks, including slot and mask at the attribute
call. KON and EON cycles come from Redux's SPU store tap.

```sh
D="$PWD/build/pc/r4subtick1fix1"
mkdir -p "$D"
cp build/pc/r4-state/pre-jingle.state "$D/pre-jingle.state"
SDL_AUDIODRIVER=dummy MML_R4_SUBTICK=1 MML_REDUX_SPU_LIVE=1 MML_REDUX_SPU_STORES=1 \
  MML_REDUX_SPU_WAV="$D/measured-live.wav" MML_REDUX_SPU_PARTS="$D/measured-live.parts" \
  .venv/bin/python tools/pc/redux_libsnd.py $P --redux "$R" --until-pass 7600 --timeout 1500 \
  --out "$D/measured-live" --log "$D/measured-live.log"
MML_R4_SUBTICK=1 MML_REDUX_SPU_STORES=1 .venv/bin/python tools/pc/r4_play.py \
  --redux "$R" --state "$D/pre-jingle.state" --headless --unlimited --interpreter \
  --spu-wav "$D/measured-load.wav" --spu-parts "$D/measured-load.parts" --log "$D/measured-load.log"
make pc
.venv/bin/python tools/pc/r4_alloc_input.py --build "$D/native-trace"
MML_R4_EON_TRACE=1 .venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7600 \
  --program "$D/native-trace/pc_game" --log "$D/native.log" --trace-state -- \
  --trace-sound --audio-wav "$D/native.wav"
.venv/bin/python tools/pc/r4_subtick_fit.py "$D/measured-live.log" "$D/measured-load.log" "$D/native.log"
```

The retail disassembly can be read with `mipsel-linux-gnu-objdump -d
--start-address=0x800725e0 --stop-address=0x800729e0 build/us/main.elf`.

The native trial uses the private link recipe in `r4_eon_history.py`
with an instrumented sequencer object and linker wraps for key-off,
key-on, EON and mixer render. Use the full model above at the tick's key
flush and log both the logical and mixer sample. Run the same press list
under `game_run.py --frames 7600 --trace-state`, with `--trace-sound`
and `--audio-wav` for the game. Use the r4live1 interpreter cold-boot
WAV from the procedure above as the reference. The three commands use
each native WAV's first KON.

```sh
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4live1/redux.wav \
  --native build/pc/r4subtick1/control/a.wav --jingle-key-sample 9827533 --require
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4live1/redux.wav \
  --native build/pc/r4subtick1/prototype/a.wav --jingle-key-sample 9827562 --require
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4live1/redux.wav \
  --native build/pc/r4subtick1/prototype/a-phase.wav --jingle-key-sample 9827562 --require
```

For R4b use
`cd:9+400 START` and `cd:9+700 START`; add `pass:4400 START` to skip
the scene for R4c. Run R5 with `config/pc_r5_bgm.press`, an audio WAV
sink and the same state and sound traces, then use `libsnd_live.py --bgm`
against the retained R5 trace.

**Recommendation.** Keep the existing first-frame latch under R-Q1 and
defer adopting the cost model as FUNCTIONAL PC behaviour. It is accurate
on the R4a sequencer path, but gives no S20 RMS gain and changes stage
audio and the key/voice observations used by libsnd fixtures. Even with
tick membership restored, R5 still loses two expected voice groups for
an unexplained reason, first at play 1 tick 7705, so the model changes
voice-state outcomes beyond trace tagging. Revisit
after R-Q3's console ENVX evidence. If the console supports a cause-2
change, compare it alone and together with this timing model against the
same cold-boot reference. ENVX affects allocation before KON, and moving
KON changes the elapsed envelope time seen on a later tick. The two
effects need to be measured together before assigning any S20 gain.

### R4a sequencer write timing (m7-r4subtick2)

A private native trial separated the sequencer's logical key writes from
physical KOFF/KON in the mixer. It emitted the observer records and
updated the S19 key shadow in the originating tick. A later render split
applied the KOFF, then KON and EON with the existing first-frame latch
(R-Q1). Direct paths such as `SsUtKeyOnV` and menu tones used their
existing timing. Voice attributes still reached the mixer at dispatch.

The trial used the measured empty path to KOFF (19,713 CPU cycles from
vblank) plus 1,014 cycles per full attribute update and 827 per
volume-only update, with 90 more cycles to KON. The entry and attribute
measurements are in the preceding study. The empty path includes the
ENVX history sweep at `0x800725e0`, the two slot walks and the call into
`SpuSetKey`. The sweep duration varies with the observed path. The trial
used nearest-sample conversion (768 CPU cycles per sample) and the
native vblank's fixed 735-frame interval. Its opening KON gap matches
Redux at 747 samples, but the cumulative KON clock diverges by up to
31 samples on these groups relative to the opening KON.

The reference was a local interpreter cold boot with the SCPH-7001 BIOS,
Redux `6a5223a169b6fff6001128f505c5906f586a424d`, patches 0001–0007 and
`MML_REDUX_SPU_TERMINAL_READBACK=1`. Its first two KON stores are at
samples 10949145 and 10949892. The results use the unchanged S20 envelope
alignment, first-KON-plus-10-second window, −60 dBFS floor and tolerances.

| Native run | RMS windows within ±1 dB | Bands within ±3 dB, L / R | S20 |
|---|---:|---:|---|
| BASE | 151/166 | 21/21 / 21/21 | FAIL |
| Private logical/physical timing trial | 149/166 | 21/21 / 21/21 | FAIL |
| Only the second KON delayed by 12 samples | 164/166 | 21/21 / 21/21 | FAIL |
| Exact relative KON timestamps for all 15 chords | 165/165 | 21/21 / 21/21 | PASS, capture-specific diagnostic |
| Measured Redux cadence, with 0 or 64 samples of render lead | 165/165 each | 21/21 / 21/21 each | PASS, private timing diagnostic |

The exact-KON diagnostic used the observed relative timestamps and a
common 32-sample lead to keep every queued write at or after its
originating vblank. It retained native allocation, KOFF timing and the
first-frame EON latch. Its judged RMS errors span −0.17 to +0.16 dB.
There are 35 quiet windows. The second-KON-only run misses left +6.3 s by
−1.02 dB and is still above the floor at left +8.2 s (−59.34 dBFS versus
−60.13 dBFS). Forcing the allocator to release ended voice 7 before the
group-8 pick restores the reference masks `0x1880` and `0x6080`.
The owner-only WAV is byte-identical to BASE, and adding this allocation
change to the second-KON control yields the same WAV as the second-KON
control alone. The Redux history sweep reads voice 7's ENVX as zero at
sample 11036587 + 434/768, before the group-8 pick. The native trial
reads zero but still holds that voice's old owner at its group-8 dispatch
(sample 9914998). The next Redux sweep observes zero on voices 7, 11
and 12 at sample 11037322, before group 8 keys on at sample 11037331.
At +8.2 s the two captures have only wet output. The exact-KON replay
brings that window below the floor without the owner correction.

The timed trial preserves S21 on R5 (3/3 rewinds and 4,950/5,059 voice
matches). Its R4b door XA WAV is byte-identical to BASE for 10,736,595
frames. R4a sampled gameplay and RNG state match for 7,601 rows, and the
generated pass-7500 cards are byte-identical. For R4c, the objective
comparison against fresh patched Redux used each capture's first stage
KON and the next 90 seconds. BASE meets the ±1 dB diagnostic threshold
in 1,111/1,800 channel-windows and the timed trial in 1,114/1,800, with
21/21 bands per channel in both. The timed trial differs from BASE in
3,915,615 of 3,969,000 stereo frames. The zero-lead Redux cadence trial
meets the threshold in 1,102/1,800 channel-windows, with 21/21 bands per
channel, and differs from BASE in 3,916,001 of 3,969,000 stereo frames.
The S23 monitor and listening check remains with the user.

Black-box measurements over 605 frames on Clozer and 3,795 on the tree
route give Redux a vblank period of 564,398 CPU cycles (149.978 ticks).
That is 82 cycles shorter than native's 564,480 cycles (735 × 768) and
accounts for about 29.5 samples of drift from the first to the last
jingle group. The cadence trial subtracts this Redux-specific difference
per tick since the latest fresh sequence start from the measured store
offsets. Both choices of render lead span −0.17 to +0.16 dB across the
judged windows. S20 measures agreement with the R-Q4 Redux capture and
its cadence. The psx-spx figure of 59.826 Hz gives about 566,100 cycles
per vblank, longer than native's period. The user ruled on 2026-11-11
that game vblank stays at 150 ticks. An earlier scratch build changed
game vblank to 149.978 ticks, moved Clozer's CD finishes into alignment
with Redux for finishes 1–11, and moved the first `rand_calls` difference
to pass 8312. [Clozer measurements and acknowledged deviations](pc-port/boot-rung-ram-comparison.md#boot-rung-ram-comparison).

The trial clamps a negative offset to the dispatch boundary. Reanchoring
at a fresh play and clamping can hide timing errors across longer scores
and overlapping sequences. **Option 1 (R-Q5)** proposed Redux's measured 149.978-tick vblank for the sequencer/audio clock
while retaining the 150-tick game vblank. The console sequencer ticks on the vblank IRQ.
Option 1 would decouple the audio and game clocks, narrowing the 2026-11-11 ruling for audio
and introducing an acknowledged deviation from the console timing described by psx-spx.
The user chose option 4 on 2026-11-29, scaling the S20 reference. A production clock under
option 1 would carry Redux phase across
starts, rewinds and overlapping sequences and preserve the order of
game-visible ENVX reads and key shadow updates alongside direct and CD
audio. [D9 clock tie-in](sound-d9-plan.md#clock-tie-in).
The private trials and local logs are under `build/pc/r4subtick2/`.

### S20 reference cadence (m7-s20scale1)

R-Q5 (2026-11-29) stretches the continuous R-Q4 Redux recording about
the existing global envelope anchor by exactly 564,480/564,398. The
comparator verifies the original WAV against the terminal-readback
record in `libsnd.json`, then resamples the comparison interval with a
normalized 32-tap Hann-windowed sinc. The pitch drops by 0.0145%, about
0.25 cent within 400-cent bands. The native window starts at sample
9,827,533 and runs for ten seconds. The selected Redux region contains
sequenced audio and its reverb tail, with zero CD signal in both
component channels. The R4c first-stage-KON comparison uses its own
90-second path.

| Redux reference | Cadence scale | RMS within ±1 dB | RMS range | Bands within ±3 dB (L/R) | S20 |
| --- | --- | ---: | --- | --- | --- |
| Fresh R-Q4 WAV | Off | 149/166 | −1.18 to +1.54 dB | 21/21 each | FAIL |
| Fresh R-Q4 WAV | On | 149/166 | −1.18 to +1.52 dB | 21/21 each | FAIL |
| Archived r4subtick2 WAV | Off | 151/166 | −1.18 to +1.50 dB | 21/21 each | FAIL |
| Archived r4subtick2 WAV | On | 151/166 | −1.18 to +1.45 dB | 21/21 each | FAIL |

The fresh reference and its `libsnd.json` are under `build/pc/s20scale1/`.
The unscaled WAV has SHA-256
`b2ffa043ed0cbef59929324edbdde2cf89031765c5d090e2652da4249827ab47`.
The archived WAV under `build/pc/r4subtick2/` has SHA-256
`a3495e2150fbcd9944ee5c5adc679e0fc02219ddf6eb8225fd014bb6effaf173`
and predates WAV binding in `libsnd.json`. The two references have the
same sample indices for the 15 KON groups, with different voice masks at
groups 8 and 9 (fresh `0x3800`/`0x5800`, archived `0x1880`/`0x6080`).
The fresh reference has two extra left-channel misses at +2.8 s and +3.0 s from changes in its own dry and wet
components. The cause of the Redux-side changes remains open.

The first gap between KON groups is 735 samples on native and 747 on
Redux. Scaling adds about 0.11 sample to the Redux gap. The 12-sample
store-phase residual (0.27 ms) accounts for most of the archival mismatch. Against the
archived reference, delaying the second KON reached 164/166, and replaying all 15 KONs reached
165/165 in the private r4subtick2 trial. The separate private Redux cadence trial also measured 165/165.
The fresh scaled run
still misses on the left at +2.8, +3.0, +3.1, +5.8, +6.3, +7.5 and +8.2 s,
and on the right at +3.6, +5.1, +5.9, +6.0, +6.2 and +7.8 through +8.2 s.
The left +8.2 s wet tail fails the floor rule (native −59.03 dBFS,
scaled Redux −60.08 dBFS). The opening write phase and the tail remain
visible after the cadence correction.

**R-Q6 (user, 2026-11-29)** closes S20 as an acknowledged deviation measured against the Redux emulator.
The results above apply to those captures. The comparison retains its window, floor, tolerances and diagnostic verdict.
The user’s S23 listening check is the 1.0 audio sign-off. Further S20 investigation is optional after 1.0.
[S23 listening list](pc-port/libsnd-libspu-stubs.md#listening-list-d9-s23).

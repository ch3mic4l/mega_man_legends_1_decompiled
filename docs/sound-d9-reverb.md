# D9 S14: the SPU reverb

The reverb unit in `src/pc/spu/reverb.c`, written from psx-spx (`SPU Reverb Registers`, `SPU Reverb Formula`, `Reverb Buffer
Resampling`, `Reverb Computation Order`, `SPU Reverb Examples`). No other implementation was read. Tags: **[P]** psx-spx
states it, **[R]** measured in PCSX-Redux as a black box, **[A]** an assumption psx-spx leaves open. Recording R1 (D9 S18,
`m7-sndphase1-r1`) measured the register values the game's library writes and when (below, "Redux recordings R1 and R3"); the core's
work area was compared with recording R3 in S20 (`m7-sndreverb2-r1`, "Work area: native against R3"); mixed audio is measured by the R4 tap below but still fails S20 acceptance
(see "Status"). Where R1 contradicts a row, the row says so and the recording wins; S20 made the code follow it.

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
| Intermediate sums (the COMB sum, the APF stages) are not saturated; the output after the output volume is | [A] (Redux saturates them; they part only on overflow, m7-r4ref1) |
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
| The input is the sum of the EON voices after their voice volume, clamped to 16 bits, from this frame (the live EON register; Redux latches each voice's bit at its key-on, m7-r4ref1: the R4a difference) | [A] |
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

Prepare once (already captured by lane3, 21,161,385 bytes):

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

R4c is **to be compared by S23**, beside `build/pc/listen/stage1-bgm.wav` (`docs/pc-port.md`, "Listening list (D9 S23)").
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

Compare **R4a** for S20:

```
.venv/bin/python tools/pc/wet_compare.py --redux build/pc/r4a-jingle.wav --native build/pc/s20-reverb.wav --start 228.0 --end 238.0
```

`build/pc/s20-reverb.wav` is the first command of the previous section; 228.0..238.0 s is the jingle (vblank 13,679 = 227.98 s at 735
frames a vblank) and its tail. The tool finds that window in R4 by the 10 ms envelope's correlation, then judges the ruled tolerances
(2026-11-10): RMS per 100 ms within ±1 dB on each channel, and the long-term spectrum of each channel within ±3 dB in each of the 21
third-octave bands from 100 Hz to 10 kHz (per channel: a mono sum would cancel opposite-phase content; a band with no power in both
counts as equal). The last line is `wet-compare: PASS|FAIL (native A..B s)` and the exit code is 0/1, always
from the global RMS and band judgement, including when `--realign-ms` is enabled. PASS drops the label "reverb unverified".

`--start`/`--end` are positions in the **native** file: keep 228.0 and 238.0 for a recording begun at the saved state, including any
silence while starting the window. The Redux offset is searched across the recording, rather than assumed to start at boot.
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

## Status: unverified against Redux

The registers (R1), work area's cells (R3), and emulated-clock mixed audio (R4 tap) are measured (above).
The R4a tap still fails the global RMS comparison (122/167; 153/167 against the live-send reference, m7-r4ref1: the DSP
matches Redux bit for bit, the reverb send differs, a question for the user), so the audio is labeled
**"reverb unverified"** until R4's comparison passes, and the label
"no reverb" is not dropped as a *measured* claim. Own render, jingle window 228.0..236.5 s of `build/pc/gover-reverb.wav`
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

**Proposed acceptance criterion (a question for the user).** (1) The DSP counts as verified against Redux by the
declared-start trace (every stage equal for impulse, step and in-range noise) and by the exact replay of Redux's whole
capture (881,871/881,871 wet frames under Redux's send). (2) R4a is judged against the reference whose send matches the
native reading the user picks: **keep the live EON send** (psx-spx's register, no latch) and judge against `redux-live.wav`
(now 153/167, still FAIL by the ruled ±1 dB rule; the 14 windows to be attributed next), or **adopt Redux's key-on latch**
as an [R] rule in the native mixer and judge against `redux.wav`. The two [A] overflow points (input clip before or after
the FIR; APF intermediates saturated or not) need a ruling only if hardware evidence appears; neither moves R4a's count.

Ignored evidence under `build/pc/r4ref1/` (Redux files copied from `build/pc/r4wet1/`, unchanged):

| File | SHA-256 |
|---|---|
| native.wav | `4c92f81234db02363ab1ff2ace6f60ec239632d242b7785c4fe5e08e475229cc` |
| redux.wav | `8101c0a634d01a5efb7441b73d4f729701f023e3cfb7eec3730260d7eb61a973` |
| redux-live.wav | `f7b82fe4a1aeeace23c11305f7835e24ddefe003c66ef2d6fabf67ebeff8e834` |
| redux.log | `8b2fea67d47c29c519a6e7b9aa37b5aece7cad3dd34c212a896019bcfcab1cc8` |
| redux.wet | `393e17c20ed3d3945f9cfe8c0b67c7948a73d926c3c89a8a36846856322fdddd` |
| redux.voices | `dbf113ad9554ed1dcc8ec8e283f6218d5d7859a789e984dec96741faaec3dfec` |

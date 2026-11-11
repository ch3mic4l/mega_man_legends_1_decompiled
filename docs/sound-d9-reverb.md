# D9 S14: the SPU reverb

The reverb unit in `src/pc/spu/reverb.c`, written from psx-spx (`SPU Reverb Registers`, `SPU Reverb Formula`, `Reverb Buffer
Resampling`, `Reverb Computation Order`, `SPU Reverb Examples`). No other implementation was read. Tags: **[P]** psx-spx
states it, **[R]** measured in PCSX-Redux as a black box, **[A]** an assumption psx-spx leaves open. Recording R1 (D9 S18,
`m7-sndphase1-r1`) measured the register values the game's library writes and when (below, "Redux recordings R1 and R3"); the core's
work area was compared with recording R3 in S20 (`m7-sndreverb2-r1`, "Work area: native against R3"); the audio is still unmeasured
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
| Intermediate sums (the COMB sum, the APF stages) are not saturated; the output after the output volume is | [A] |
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
| The input is the sum of the EON voices after their voice volume, clamped to 16 bits, from this frame | [A] |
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
OpenBIOS preference. **Do not open Configuration > Emulation:** this build aborts in ImGui (`src/gui/gui.cc:2278`, BIOS text
box lacks room for its NUL). Relative BIOS, state and log paths resolve against the repository root.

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
counts as equal). PASS drops the label "reverb unverified".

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

The registers (R1) and the work area's cells (R3) are measured (above). No capture holds wet audio, so the audio is labeled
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
3. **Wet audio** (the pass criterion). **R4; the comparison is ready ("Wet audio: what R4's comparison runs").** No tool in the repo records Redux's audio. Either run Redux with its window and record
   the monitor of its audio output (`parec`/`pw-record`) using **R4a's 20-second state procedure above**. R4b (50 s) and
   R4c (90 s) separately supply S22/S23. Alternatively add a capture if Redux's Lua API offers one (not checked). Compare against `gover-reverb.wav` after aligning on the
   first key on: RMS per 100 ms window within 1 dB over the jingle and its tail, and the long-term spectrum within 3 dB per
   third-octave band from 100 Hz to 10 kHz. **Those tolerances are ruled (user, 2026-11-10): they are S20's pass line.**

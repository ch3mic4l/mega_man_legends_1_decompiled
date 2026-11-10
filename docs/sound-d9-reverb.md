# D9 S14: the SPU reverb

The reverb unit in `src/pc/spu/reverb.c`, written from psx-spx (`SPU Reverb Registers`, `SPU Reverb Formula`, `Reverb Buffer
Resampling`, `Reverb Computation Order`, `SPU Reverb Examples`). No other implementation was read. Tags: **[P]** psx-spx
states it, **[R]** measured in PCSX-Redux as a black box, **[A]** an assumption psx-spx leaves open. No rule is [R] yet:
nothing has been measured against Redux (see "Status").

## Rules

| Rule | Tag |
|---|---|
| The work area is sound RAM: `mBASE..7FFFEh`, the same RAM the voices read; mBASE = (80000h - size) / 8 in 8-byte units | [P] |
| Writing mBASE sets the current buffer address; after every right-side step `BufferAddress = MAX(mBASE, (BufferAddress+2) AND 7FFFEh)` | [P] |
| Every address is relative to the buffer address and wraps within `mBASE..7FFFEh`; src/dst/disp registers count 8 bytes | [P] |
| The formula: SAME, DIFF (the other side's `d` register), COMB1..4, APF1, APF2, output | [P] |
| Memory accesses in the "Reverb Computation Order" list, so aliased offsets see the same values as listed | [P] |
| Volume products divided by 8000h; values written to memory saturate to 16 bits | [P] |
| Division as an arithmetic shift right by 15 (floor), as in the mixer | [A] |
| Intermediate sums (the COMB sum, the APF stages) are not saturated; the output after the output volume is | [A] |
| Left on one 44,100 Hz cycle, right on the next | [P] |
| The pairing starts on left at reset | [A] |
| Input and output resampled with the 39-tap FIR's coefficients | [P] |
| Input: the FIR sum `>> 15`, clamped, taken on the channel's own cycle. Output: the new sample on its cycle and 0 on the other through the same FIR, `>> 14` (gain 2, as a zero-stuffed stream loses half its level), clamped | [A] |
| The output volume (`vLOUT`/`vROUT`) applies before the output FIR, the formula's order | [A] |
| SPUCNT bit 7 clear: nothing is written, every read and the output continue | [P] |
| The preset registers and sizes | [P] (table in `reverb.c`) |
| Reverb type numbers: 1 Room, 2 Studio Small, 3 Studio Medium, 4 Studio Large, 5 Hall, 6 Space Echo, 7 Chaos Echo, 8 Delay, 9 Half Echo | [A] the library's public mode order; psx-spx names the presets but not their numbers |
| Type 0 or an unknown type: the unit does nothing (psx-spx's "Reverb off" example is silent in a 16-byte dummy area) | [A] |
| Changing the type does not clear the work area (psx-spx asks the program to zero-fill it) | [P] |
| The input is the sum of the EON voices after their voice volume, clamped to 16 bits, from this frame | [A] |
| The wet output joins the voice and CD sum before the main volume | [A] |
| A voice's EON bit follows the keyed tone's mode byte (VAB tone +1, psx-spx: 0 normal, 4 reverb), written at key on | [P] the byte, [A] the moment |
| `SsUtReverbOn` is the master enable; `SsSetRVol` sets `vLOUT`/`vROUT` (`v * 7FFFh / 7Fh`); `SsUtSetReverbDepth` is recorded only | [A] (the game passes 0x40 to both) |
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
mode 4 (`docs/sound-d9-study.md`), so they feed the unit. The capture counts the writes per register (the 32 preset registers
2 each, `vLOUT`/`vROUT` 6, mBASE 3) but holds **no values and no audio**.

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

## Status: unverified against Redux

No capture holds wet audio or the reverb register values, so the audio is labeled **"reverb unverified"** and the label
"no reverb" is not dropped as a *measured* claim. Own render, jingle window 228.0..236.5 s of `build/pc/gover-reverb.wav`
against the dry `gover-no-reverb.wav`: RMS per second +26 % to +37 %, 192 of 749,700 samples at the post-main-volume ceiling
(the dry one 0), and a tail after the jingle (236 s: 41 dry, 503 wet). Those figures are the render, not a comparison.

### The Redux recording needed

Scheduled by the orchestrator, not run by a lane. Input script: the `$P` presses of `docs/pc-port.md`, "Game-over jingle".

1. **Register values** (cheap, decides the [A] items). Extend `redux/libsnd_probe.lua`'s passive SPU Write breakpoint with one
   line per store that changes the value, for `1F801D84/86` (`vLOUT/vROUT`), `D98/9A` (EON), `DA2` (mBASE), `DAA` (SPUCNT bit
   7) and `DC0..DFE`. Command: `.venv/bin/python tools/pc/redux_libsnd.py $P --until-pass 7600 --timeout 1500 --out
   build/pc/libsnd-reverb` (the tool the game-over capture was made with; these presses and `--until-pass` are the PC path's, to be
   checked against the Redux route). Runtime not measured; the `--timeout` is a bound. It answers the type-to-preset mapping, which of `SsSetRVol`/`SsUtSetReverbDepth` programs the output and at what
   scale, and the EON mask per voice during the jingle.
2. **Work-area contents** (decides the core itself). SPU RAM decoded transiently from Redux save states, as the bank study did
   (`docs/sound-d9-study.md`, "Bank RAM and SPU RAM"), at a few vblanks inside the jingle, against `pc_game`'s work area at the
   same vblanks; written under `build/` only. Compare 7E0C0h..7FFFEh modulo the buffer rotation.
3. **Wet audio** (the pass criterion). No tool in the repo records Redux's audio. Either run Redux with its window and record
   the monitor of its audio output (`parec`/`pw-record`, real time, about 4 minutes from boot to the end of the jingle), or add
   a capture to the probe if Redux's Lua API offers one (not checked). Compare against `gover-reverb.wav` after aligning on the
   first key on: RMS per 100 ms window within 1 dB over the jingle and its tail, and the long-term spectrum within 3 dB per
   third-octave band from 100 Hz to 10 kHz. **Those tolerances are ruled (user, 2026-11-10): they are S20's pass line.**

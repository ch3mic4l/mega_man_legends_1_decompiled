## Software SPU (D9)

D9 steps S3, S4 and S5 (`docs/sound-d9-plan.md`): the core of the software SPU, its ADSR envelope and its mixer, written from psx-spx "SPU" alone (no other implementation
was read, no Sony library code, no disc bytes). It is integer only and deterministic, keeps its state native (`NATIVE_ONLY`, C3)
and never reads `ps1ram`: a caller hands it bytes and SPU byte addresses (`u32`, 0 .. 512 KiB - 1). The S9 libsnd VAB HLE now writes bank bodies through `src/pc/spu/spu.h` at the game-supplied bases, keeps a copied length table, and returns sample byte addresses. It uses the existing checked RAM/DMA-span APIs; no S3 source changed. S10 now builds sequence voice events on that storage through the S3 interface; S8/S11 add shared voice ownership and direct effects. S9 itself does not key on or allocate voices.

**Layout.** `src/pc/spu/` (in `libpcrt.a`): `spu.h` (the interface and its constants), `spu_ram.c` (the 512 KiB sound RAM,
the checked CPU and DMA writes and reads), `adpcm.c` (the SPU-ADPCM decoder), `voice.c` (the 24 voices), `adsr.c` (S4: the envelope, `adsr.h` its header, internal to `src/pc/spu/`), `mix.c` (S5: the volumes, the CD input, the mix and
`pc_spu_render`), `reverb.c` (S5: the reverb stub). Test:
`src/pc/sputest/`.

**Implemented.**
- Sound RAM: `pc_spu_write` / `pc_spu_read` copy a span only when all of it lies inside 512 KiB (else -1, nothing copied);
  `pc_spu_dma_span` / `pc_spu_dma_write` move whole 64-byte DMA blocks, the last one padded from the caller's buffer.
- ADPCM (`pc_spu_adpcm_decode`): the 16-byte block, 28 nibbles low nibble first, shifts 0..12 (13..15 act as 9), the five
  filters of "Pos/neg Tables", the rounding `+32` and the clamp to 16 bits, two history samples carried across blocks; the
  flag byte is returned.
- Voices (`pc_spu_voice_set`, `pc_spu_key_on`, `pc_spu_key_off`, `pc_spu_voice_state`, `pc_spu_voice_step`): the start,
  repeat, pitch, volume and ADSR registers (addresses rounded down to 8 bytes); key on by mask (current address = start,
  ENDX cleared, attack from level 0); the flag codes 0..3 (Loop Start latches the repeat address, Loop End sets ENDX and jumps
  to it after the block, code 1 also forces the release at level 0); the 4.12 pitch counter with the step clamped to 4000h;
  the 4-point Gaussian interpolation with psx-spx's 512-entry table, its history carried across blocks.
- Envelope (`adsr.c`, step S4; `voice.c` keeps one `PcSpuEnv` per voice and ticks it once per `pc_spu_voice_step`, before the
  sample is multiplied: `out[1] = (sample * level) >> 15`): attack, decay, sustain and release from the ADSR1/ADSR2 bit
  fields, linear and exponential, psx-spx's envelope pseudocode for the step and the counter increment (shifts below 11
  scale the step, 11 and up divide the increment; the exponential increase above 6000h at a quarter, at shift 10 half and
  half; the exponential decrease scaled by the level), the sustain level `(N+1)*800h`, the rates that never step (attack and
  sustain rate 7Fh, release shift 1Fh), the clamp to 0..7FFFh. Key on starts attack at level 0; key off sends attack, decay
  or sustain to release; flag code 1 sets release at level 0; release reaching 0 ends the voice's envelope (phase OFF).
- Volumes (S5, `mix.c`): the voice volumes (written through `pc_spu_voice_set`, `PC_SPU_SET_VOL`) and the main volume
  (`pc_spu_main_volume`) in psx-spx's register format (`PC_SPU_VOL_*`). Direct mode (bit 15 clear): the level is the
  register shifted left by one (-8000h..+7FFEh), applied from the next frame. Sweep mode (bit 15 set): linear or exponential,
  increase or decrease, phase negative, shift and step, starting at the current level and stepped by `pc_spu_sweep_tick`, the
  line-by-line form of psx-spx "Envelope Operation depending on Shift/Step/Mode/Direction" (the ADSR envelope keeps its own
  step in `adsr.c`; the two differ in rounding, see the deviations).
  `pc_spu_volume_level` reads the current levels (VOLX, MVOLX).
- CD input (S5): `pc_spu_cd_input` queues stereo frames and sets the CD volume (AVOLL/AVOLR, plain signed 16-bit); each
  rendered frame takes one queued frame. No CD drive model: the caller (the CD/XA side) hands it samples.
- Mix (S5, `pc_spu_render(out, frames)`): per 44,100 Hz frame, in psx-spx's state-machine order (voice 0, the CD input,
  then voices 1..23), each voice steps once (`pc_spu_voice_step`, which returns its envelope level ENVX), its raw sample
  `out[0]` is multiplied by its effective volume `(ENVX * VOLX) >> 15` (`(sample * eff) >> 15`, clamped; the order psx-spx
  "ENVX" gives), the CD frame times the CD volume is added, the sum is clamped to 16 bits once, multiplied by the main
  volume and clamped again. The key-on mask and ENDX are untouched by the mixer.
- Reverb (`reverb.c`, step S14): the psx-spx unit in sound RAM, fed by the voices whose send was latched at their key on
  (EON and SPUCNT bit 7, [R] below); its output joins the sum before the main volume (`docs/sound-d9-reverb.md`, with what is
  not yet measured).

**Render contract (for S6, S7).** `pc_spu_render(int16_t *out, unsigned frames)` writes `frames` stereo frames at
44,100 Hz, interleaved left, right, signed 16-bit; `frames` 0 or `out` NULL does nothing. It is integer only and reads no
host time: the same sequence of calls gives the same samples on every host. The caller decides how many frames to render
and when: S6 (the frame clock) owns the number of frames per video frame and calls it; S7 (SDL output) only queues the
buffer it returns. `pc_spu_voice_step` stays for tests that step one voice. `pc_spu_reset` also clears the mixer, the CD
queue and the reverb settings (the main volume is 0 after a reset).

**Placeholders.**
- Reverb: implemented (S14), not yet measured against Redux (`docs/sound-d9-reverb.md`).
- Not modelled at all: the pitch modulation (PMON), the noise generator, the capture buffers, external audio (BVOL) and
  the SPUCNT enable and mute bits.

**Sources.** psx-spx: "SPU Overview", "SPU Memory layout", "SPU ADPCM Samples" (the block, "Flag Bits"), "CDROM XA Audio
ADPCM Compression" (decode_28_nibbles, "Pos/neg Tables", the reserved shifts), "SPU Voice Registers" (SSA, LSAX),
"SPU ADPCM Pitch" ("Pitch Counter", "4-Point Gaussian Interpolation" and its table), "Voice Flags" (KON, KOFF, ENDX), "ENVX";
"SPU Volume and ADSR Generator" (for S4 the ADSR1/ADSR2 fields, the sustain level, the envelope operation pseudocode,
"Exponential Increase is a fake", the all-ones rate, "release ends at 0"; for S5 VOLL/VOLR, MVOLL/MVOLR, "Sweep Volume Mode", "Envelope Operation depending on
Shift/Step/Mode/Direction", VOLX, MVOLX), "SPU Control and Status Register" (AVOLL/AVOLR) and "SPU Internal State Machine
from SPU RAM Timing" (the voice order), "Flag Bits" (code 1 "Force Release and set ADSR Level to Zero").
One PCSX-Redux run (black box, never its source): the DMA block size (`docs/sound-d9-study.md`). Each source file names its
sections; a choice psx-spx leaves open is marked [A] in the code.

**Acknowledged deviations.** Choices where psx-spx is silent, incomplete core features, and reference differences kept:
- The DMA block is 64 bytes: observed in PCSX-Redux (1,120 logical bytes moved 1,152), not given by psx-spx.
- [A] Filters 5..7 decode as filter 0 (psx-spx lists 0..4 only).
- [A] The ADPCM "/64" is a floor (an arithmetic shift), as in the XA decoder (`src/pc/cd/xa.c`).
- [A] A block read that starts in the last 15 bytes of sound RAM wraps to address 0.
- [A] ENDX is set when the Loop End block is left, together with the jump.
- [A] The decoder and interpolation history restart at zero on every key on; the repeat address is kept until a Loop Start
  block replaces it.
- A voice never keyed on is silent (its step writes zeros).
- The Gaussian sum is clamped to 16 bits as a guard only: the table's four-entry sums are 7F7Fh..7F81h.
- PMON, noise, captures, external audio and the SPUCNT enable and mute
  bits absent.
- [A] Where the mix saturates (psx-spx gives the products as `>> 15` but not the clamp points): each voice product and the
  CD product are clamped to 16 bits, the 32-bit sum is clamped once, then the main-volume product is clamped.
- [A] The CD input joins the sum after voice 0 and before the main volume, as the state machine lists it.
- [R] The reverb send is latched at each key on's sample and held to the next key on (user ruling 2026-11-27, m7-r4latch1):
  the voice's first frame after `pc_spu_key_on` takes its EON bit and SPUCNT bit 7 (`pc_spu_voice_latch_sends`), so the
  same tick's EON store counts; a later EON store or a key off does not change it. Redux-attested (m7-r4ref1: its whole R4a
  capture replays exactly under this latch); psx-spx's EON text gives the routing only. `docs/sound-d9-reverb.md`, "The
  reverb send: key-on latch".
- The reverb unit saturates only what it writes to memory and its output (psx-spx); its intermediate sums (the reflection
  sum before the IIR, the comb sum, the APF working values) stay unclipped, though Redux clips some (user ruling 2026-11-27:
  no intermediate saturation; `docs/sound-d9-reverb.md`, "Rules").
- [A] Each volume clocks once per frame, before its level is used.
- [A] The sweep counter restarts from 0 after a step and on every register write (psx-spx does not say how it wraps).
- [A] In the volume sweeps (`mix.c`) the pseudo-code's divisions (`/4`, `/2`, `*Level/8000h`) truncate toward zero (the
  ADSR envelope's exponential decrease rounds down instead, below); the "phase negative" exponential
  decrease is not special-cased; the 0x76~0x6A rate oddity psx-spx mentions is not modelled.
- [A] The CD input queue holds 18,816 frames (two sectors of 18,900 Hz mono XA at 44,100 Hz; 4,096 until m7-sndxadrop1); an empty
  queue gives silence, a full one refuses more (no drive timing).
- Redux reference XA cadence (m7-sndxa4): its CD read interrupts accumulate delivery lateness, inserting 97 isolated
  silent frames on a 2,352-frame packet lattice in the inspected original S22 sustained-content interval (95 in the
  judged span; about 59 ppm; interpreter control
  about 184 ppm). Native keeps the documented sample clock/zigzag path and does not imitate those gaps. With only
  reference packet-gap compensation and one global content anchor, S22 level passes 732/732 RMS and 42/42 bands
  at the original tolerances (`docs/sound-d9-xa.md`). Drive-path start only passes; scene-to-command scheduling is
  untested (±1 vblank), so whole-scene start acceptance remains unproved. No production change.
- [A] The main volume and the CD volume are 0 after `pc_spu_reset` (the game sets them: `SsSetMVol`, `SsSetSerialVol`, D9 S8).
- [A] Envelope: the step and the counter increment are worked out afresh every tick from the current level; bit 15 of the
  counter is cleared when the level steps; each phase starts its counter at zero; the exponential decrease rounds down
  (toward minus infinity), so a slow release still reaches zero; the tick tests the transition for the phase that supplied
  its step. At a sustain threshold of 8000h, decay still has its own tick. [M] The disc v3 console probe with decay shift zero
  observed 7FFFh at +4 and 3FFFh by +8 (R-Q3, `docs/sound-d9-reverb.md`). Sustain holds until key off, at
  0 or at 7FFFh alike; key off in release or off changes nothing (the release is not restarted); decay's 4-bit shift never
  reaches the never-step rate, release's shift 1Fh does; the envelope ticks before the sample multiply.

**What S8 reads.** `pc_spu_voice_state` (`envx` 0..7FFFh, `phase` `PC_SPU_PHASE_OFF/ATTACK/DECAY/SUSTAIN/RELEASE`, `endx`)
is what the libspu HLE's `SpuGetKeyStatus` reads beside its key shadow. S8 (`libspu1`) answered from the shadow alone, because the
recorded runs read ENVX 0 at all 88 status calls while the status was 1 on 83. That ENVX came from a register file without the
live envelope. Since S19 [M] (R2 `r2_ks`, `docs/sound-d9-study.md`, "R2 fixture observations") the answer is the written key ×
ENVX: 1, 3 (keyed, ENVX 0), 2 (released, ENVX above 0) or 0, and -1 for an empty mask. S8 also
writes the main volume (`pc_spu_main_volume`) and the CD volume (`pc_spu_cd_input` with no frames; `pc_spu_cd_volume` reads
it back for the audio sink) and stores the reverb settings (`pc_spu_reverb_set`).

**Tests.**
- `pc_sputest` (`src/pc/sputest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3; one line
  `pc-sputest: PASS (N checks)`): every ADPCM block is built by hand. The decoder on hand-worked cases (all nibbles, every
  shift, the five filters with the floor and the clamp) and against a second decoder written independently in the test
  (divisions with an explicit floor, its own filter table) over chains of pseudo-random blocks for all 16 shifts and 8 filters;
  sound RAM bounds, DMA rounding and padding, short sources refused; the voices: an impulse through the interpolation reads
  psx-spx's table entries back (also across a block boundary), the four flag codes with the Loop Start latch, ENDX and the
  code-1 release, the pitch counter (several pitches, the 4000h clamp), key on / key off by mask (bits 24..31 ignored), bad
  voices and addresses, alignment, the wrapping block read, the voice step's determinism (`pc_spu_voice_step` alone, a long
  run twice) and `ps1ram` left untouched; the
  envelope: each phase in both modes with hand-worked levels and tick counts (shifts around the 10/11 boundary, the
  exponential knee at 6000h, the floor of the exponential decrease down to zero, the never-step rates, sustain levels
  from 0 to 15, key off in every phase, code 1 under a release that never steps, the output multiply) and a sweep of rate fields
  against a small reference model written independently in the test.
  The mixer (S5) against a small reference written independently in the test (its own register decoding and envelope step):
  two voices summed with fixed volumes, negative volumes, the clamps, the main volume, a hand vector of the envelope/volume
  order (`(ENVX * VOLX) >> 15` before the sample, a negative volume included), the CD input (volume, queue, underflow, the
  full queue, the ring wrapping past its end, a reset with frames pending), the reverb settings read back with no
  effect on the output, an empty render, the linear and exponential sweeps (increase, decrease, phase negative, all-ones
  rates, the restart on a write), a sweep on a voice, and the mixer's determinism (stereo, three voices, sweeps on voices and
  the main volume, CD input: one 6,000-frame call, the same in uneven chunks, and one call again, all identical).


# D9: native sound at the Psy-Q boundary

**Recommendation:** write libsnd HLE above a software SPU, with libspu HLE feeding the same voices.
This gives music and direct sound effects one sample memory, one set of 24 voices, and one timeline. Start with
**the game-over jingle playing and ending without a Start press**. Compare its calls, voice events and end
frame with the original in PCSX-Redux before expanding to more music and stage transitions. A first dry
render can prove that functional slice; it must be labeled as missing reverb, which these assets request.
HLE means replacing the library's functions with our own native functions. SPU is the PS1 sound chip;
a voice plays a sample, and ADSR is its attack, decay, sustain and release volume envelope.
PCM is decoded audio; EOS is sequence-end status.

Allow roughly **12–20 developer days** for a verified first implementation covering the measured paths,
including **5–8 days for the jingle's audio/replay work**. Full milestone integration assumes the native
game can reach that screen; unrelated game conversion is outside this estimate. These are estimates
for one developer familiar with the runtime, not measured costs or complete game coverage. D9 remains
the user's decision; this study changes no implementation. All option/step/contingency day ranges
are planning estimates, **not reproduced by the tool**; their arithmetic conversions are shown below.
For effort accounting, one developer day
means eight working hours. The PLAN defines a session as 2–4 supervised agent hours
(`docs/PLAN.md:407`): the full **96–160 hours = 24–80 PLAN sessions**, and the first slice's
**40–64 hours = 10–32 sessions**. These are unit conversions, not measured human/agent throughput.
The PLAN's older **+3–6 sessions = 6–24 hours** allowance (`docs/PLAN.md:418`, `docs/PLAN.md:490`)
is substantially smaller; this study includes observations, a shared renderer and sound comparisons.
It does not change that approved roadmap allowance or close D9.

The main reason is compatibility: sound results control game state, not just what reaches the speakers.
The silent stubs can admit sounds the original rejects and can leave a jingle playing forever. A software
SPU alone cannot fix this: the PC executable contains no original libsnd sequencer to drive it.

The options and milestone come first; the [call inventory](#what-the-game-calls),
[data inventory](#where-the-sound-data-lives) and [timing evidence](#contracts-clocks-and-failure-modes) follow.

## Implementation options

Estimates include new observations and tests for the measured boot/menu/first-stage paths; complete
coverage of all 98 bank paths, 38 SEP paths and rare game states is additional work. Reverb accuracy and
voice-allocation quirks dominate uncertainty. None of these estimates includes decompiling more game
closure merely to reach a sound scenario.

| Option | Rough developer days | Fidelity and risk | Test strategy |
|---|---|---|---|
| **A. High-level libsnd + PCM mixer:** native SEQ/SEP parser, banks and voice allocation; libspu feeds the mixer | 8–14 | Fastest audible route. Predecoded samples simplify rendering; approximate ADSR/interpolation/reverb reduce fidelity. PS1 addresses, loops, key status and EOS still need correct models. | API/voice-event diffs, pitch/envelope vectors, captured output and listening; list approximations. |
| **B. Software SPU + original libsnd logic** | Core: 10–20; combination: **not viable under D9** | Hardware alone lacks a sequencer. Original library logic is absent from the PC binary; an execution engine and implementation translation are excluded. | Isolated core vectors can pass while game sequencing remains absent. |
| **C. Native libsnd/libspu + shared software SPU** | **12–20**, first slice 5–8; another 5–10 if reverb/rare behavior needs extensive fitting | Recommended. Both paths share sample memory, voices and timing. Higher initial cost than A; allocation quirks remain independent of hardware accuracy. | API/event diffs plus ADPCM, loop, ADSR, pitch, clipping and reverb vectors; combined XA/voice output and timed status. |

In the same PLAN units, A is 16–56 sessions and B's standalone core is 20–80 sessions; B still has no
completion estimate for original-logic playback. C's optional 5–10-day contingency is 10–40 more
sessions; taking it all gives 17–30 days / 34–120 sessions. Its allocation is specified below.

**Why B cannot supply the sequencer:** original libsnd stays `INCLUDE_ASM`; those macros are empty for PC
(`include/include_asm.h:24–27`, `:83–84`; `docs/PLAN.md:396`). Game C wrappers are library clients.
An SPU core supplies no code to parse a SEP or allocate notes. Running the original inside the native
game would require the excluded execution engine; translating its implementation violates the source
boundary. There is no finite completion estimate for that combination within the current constraints.

In C, keep parsers/allocation above a narrow voice interface and rendering below it. Native state holds
bank ownership, sequence cursors, MIDI channel state, tempo, repeat counts and voice assignments; main
RAM retains the game's data and public slot values. Use explicit endian reads and bounds checks on
disc-derived addresses, with no host pointer written to `ps1ram`. The software SPU is an implementation
detail behind D8's API, not a new game-visible hardware-register interface. Its sample RAM must preserve
the requested bank bases, reuse and reverb workspace rather than allocating unlimited host samples.
Music notes select VH programs/tones by key range, then apply tuning, ADSR, volume/pan and channel
state to create voice events. Direct libspu requests already supply their computed attributes.
Option A's predecoded buffers would still need those semantics: the VH length table describes sample
allocation, whereas SPU playback follows addresses, ADPCM flags and envelopes. Do not invent an automatic
voice cutoff at a file boundary or keep playing an old private sample copy after its SPU RAM was replaced.

Support note on/off, program change, channel volume/pan, pitch bend, tempo, running status, end-of-track,
repeat/loop behavior and the controllers actually present in the assets. Unknown events should be
identified in local diagnostics and added to the observation matrix; silently skipping them can change
both music and timing. Probe repeats 0/1, stop vs pause vs close, voice stealing, release tails, reserved
voices and bank replacement. Do not promote the current stub's assumed play/stop rules to a specification.

## First milestone and acceptance

**The game-over jingle plays and the screen leaves its wait when it ends, without Start.** The short
`GAMEOVER.BIN` bank/SEP set in the data inventory provides a bounded case. The setup loads file 0x19, requests sound
0x41, then waits on `Sound_seq_slot_is_playing(0)` (`src/main/game_800155A4.c:802–825`). This proves more than an
arbitrary music file sounding plausible: transfer completion, parsing, voices and game-visible EOS
must agree. The recorded title phase makes no sound calls (`docs/pc-port.md:1219`), so “title music”
is not a demonstrated sequencer workload. Menu cursor SEs are the accompanying raw-voice smoke test.
Reading the command metadata at `Sound_command_records[0x41 * 4]` confirms kind 1, dispatch target
`Sound_command_start_sep`, player 0 and subsequence 0; its clear repeat flag makes the caller pass repeat count 1
(`src/main/game_80017618.c:1549`, `:1934–1938`). The expected convention is 1 = one pass, 0 = indefinite
repeat; natural end and the precise repeat behavior still need original-library measurement.
The command selects bank asset ID 0x24 and SEP asset ID 0x29. In `GAMEOVER.BIN`, these load into bank
slot 4 (requested SPU base 0x45df0) and data slot 0 (offset zero, count 1). Asset IDs, sound request
0x41 and the library's VAB/access numbers are different namespaces; the game resolves them before
calling the API (`src/main/game_80017618.c:1904–1930`).
The command-table values in this paragraph (kind, target, player, subsequence, repeat flag and asset
IDs) came from an earlier one-off metadata read and are **not reproduced by the tool**. The cited game
callers establish how those fields are consumed; the census below reproduces the archive's slots,
SPU base and data offset independently.
`tools/sound_census.py` prints the `m_gover.sep` sequence-0 row: no CC99 events, 614 delta ticks,
resolution 48 and header tempo 571,428 microseconds per quarter. The resulting **linear score length
is about 7.31 seconds**: `614 * 571428 / 48 / 1000000 = 7.3095165`. This supports a
short acceptance scenario. It does not assert the original's EOS frame or when release/reverb tails
become silent; those are exactly the measurements the milestone must collect.
That same `tools/sound_census.py` row prints 89 events: 38 note starts, 38 zero-velocity offs, three
program changes, three pitch bends, six controllers (IDs 7/10, volume/pan in the public format below)
and one end-of-track: `38 + 38 + 3 + 3 + 6 + 1 = 89`. Its `bend_values=8192` makes all three bends
center resets, so the milestone does not validate non-center bend rendering. The tool's adjacent
`m_gover.vab` row prints three programs, five samples, nine active tones, one fine-tuned tone and
`tone_modes=4:9`. This needs program/channel state and tuning; all nine active music tones request
reverb mode 4. The 5–8-day first-slice estimate allows dry output while
proving playback and EOS; matching the reference's reverb/tails is later fidelity work within the wider
estimate. Report that omission explicitly in audio comparisons, rather than accepting it as equivalent.

The following allocations belong to steps 1–5. The first-slice column is included in the full-target
column, not added to it; each column sums independently. Both exclude unrelated game conversion.

| Step | First dry jingle audio/replay slice (days) | Full measured-path target (days) |
|---|---:|---:|
| 1. Observe first | 1–1.5 | 2–3 |
| 2. Build the shared core | 2–3 | 4–7 |
| 3. Compare behavior exactly | 1–1.5 | 2–3 |
| 4. Compare sound separately | 0.5–1 | 2–4 |
| 5. Regress and expand | 0.5–1 | 2–3 |
| **Sum** | **5–8 (10–32 PLAN sessions)** | **12–20 (24–80 PLAN sessions)** |

Step 2 drives the base range: the full target adds the remaining measured sequencing paths, initial
reverb and combined XA/voice output to the dry core. Step 4 adds wet-output capture/comparison and
agreed tolerances; step 5 adds measured-route regression and bounded edge fixtures. These are the
incremental scopes beyond the first slice, rather than a second charge for its work.

The optional **5–10 days beyond the 12–20 base** cover comparison-driven overruns: step 2 gets 2–3
for reverb workspace/delay-line accuracy; step 3 gets 1–2 for rare allocation/controller/tick rules;
step 4 gets 1–3 for interpolation/reverb PCM fitting; step 5 gets 1–2 for the added regressions and
transitions. These increments sum to 5–10. Basic reverb and its initial comparison are already in the
base; invoke this contingency only when those checks expose additional work.

Proposed order and exit evidence (step numbers match the allocations above):

1. **Observe first.** Extend the existing black-box approach (`tools/pc/redux_libsnd.py:68–80`,
   `redux/libsnd_probe.lua`) to cover all 36 boundary names: its current list has 34 and omits
   `SsSeqOpen`/`SsSeqPlay`. Trace game/library origin separately; record virtual frame/tick, arguments,
   return, sample address, full enabled voice attributes, key on/off and EOS changes. Run the same
   scripted inputs twice on the same original/rebuilt revision and record disc/ELF/Redux identity.
   Capture original-library effects through observable ports/state/audio, never its implementation.
   Capture the complete game-over transition: existing player stop/close, bank replacement, new play
   and EOS. Those stop/close contracts are absent from the current music-route recordings.
   The disc has no standalone SEQ, so use an asset-free public-format SEQ fixture to exercise that
   open/play path and finite repeats through an original-library harness, as well as the native HLE.
   The replay dispatcher also omits those two SEQ calls (`src/pc/sndtest/sndtest.c:625–664`). Its current
   replay supplies no VB bytes and substitutes a two-word zero voice attribute (same file :623, :632,
   :658), which is sufficient for silent stubs, not sound. Extend that replay model for enabled voice
   attributes and local asset inputs before treating `make pc-libsnd` as a real-sound acceptance test.
2. **Build the shared core.** Verify transfers and bank/sample address mapping, then direct SE,
   ADPCM/loop/pitch/ADSR rendering and the one SEP. Headless API replay using the user's own local
   assets can precede game integration if the native game closure cannot reach game-over yet. Label
   that result “replay milestone”; the full milestone still requires the real wait to advance.
   Exercise the real caller's step 4 with the HLE too: the existing fixture covers step 2's sound
   request and idle steps, not this EOS wait (`src/pc/functest/Game_over_state.c:158–234`). That caller
   check complements replay; neither proves the complete screen route has run.
3. **Compare behavior exactly.** Same accepted IDs/access numbers, per-bank transfer counts, call
   order, selected voices/sample addresses and EOS transition at the same nominal vsync. Add
   one-tick-before/after boundary cases, two banks interleaved, all four players occupied, priority
   rejection, close/reopen and bank replacement. A current acknowledged return mismatch is not a pass
   for the new HLE: retire it with evidence or retain an explicit limitation.
4. **Compare sound separately.** Establish local capture before promising sample-exact tests. Compare
   onset, duration, pitch, envelope and stereo levels, then aligned PCM/error metrics. Use exact PCM
   for isolated deterministic decoder tests; agree tolerances for mixed output and publish differences.
   Listening supplements these checks. Redux is a repeatable reference, not proof of hardware accuracy.
   No game audio or trace bytes in git.
   Current [official Redux API documentation](https://pcsx-redux.consoledev.net/Lua/redux-basics/#spu-logger)
   describes register logging and SPD export with optional sound RAM, rather than mixed PCM capture.
   A cold capability query on this pin (`tools/redux.lock:5`, `build/pc/d9-capability/capability.log`)
   found `getCPUCycles` available but **`PCSX.SPU.Logger` absent**. Use retained breakpoint handles on
   this pin and rotate every long-running GPU listener as described below. A newer logger needs a
   separate tooling change, then timestamp/transfer validation.
   Upstream commit metadata records [a WAV capture addition on 2026-10-22](https://github.com/grumpycoders/pcsx-redux/commit/02119dcfb97ed7d5167f9aad0b9630d83584ff21),
   outside the pin's ancestry. Evaluate it separately; it was not exercised here. A tool update changes
   the rendering reference, so repeat baselines and distinguish API parity from audio fidelity.
5. **Regress and expand.** Keep synthetic, asset-free unit cases; extend existing sound replay tests
   (`docs/pc-port.md:1272`) and run the project's farm suites/sanitizers in an implementation lane.
   Recheck RAM hashes at the same rungs, plus original XA playback with serial volume, mono and
   reverb controls. Then cover first-stage music, natural end/repeats, transitions, and the two census
   edge cases before claiming wider coverage. Byte identity still requires `make check`.

This study implements no sound HLE and claims no audio equivalence. The tooling capability query is
not a sound-implementation validation. The existing replay numbers
(26,912 game calls, 3,048 compared returns, 177 acknowledged mismatches) are historical probe results,
not evidence that a real sound implementation passes (`docs/pc-port.md:1268–1270`).

## Questions for the D9 decision

- Approve C and its first measured milestone, or prefer A's earlier audible output with explicit
  envelope/reverb differences? Is the 12–20-day budget acceptable before expanding coverage?
- What is the fidelity bar: matching timing/voice decisions and convincing playback first, or a
  measured PCM tolerance including interpolation/reverb before calling D9 complete?
- Approve a separate tooling evaluation for newer WAV/SPD capture, or use timed voice/return traces
  and a listening check first? The current pin's Lua logger is absent; mixed-output capture remains
  untested in this worktree.
- Should the first implementation retain the runtime's exact-60-Hz convention? A console-rate clock
  change affects CD/video too and deserves a separate decision. Suppressed tick handling, natural
  EOS/repeat semantics, status value 3, the oversized VH lifetime and restricted SEP open counts need
  controlled observations regardless of that choice.

**Decided 2026-11-05: option C** (user), with the defaults recorded in `docs/PLAN.md` (D9). Before that decision the silent API contracts stayed; the study itself authorized no implementation, new
dependency, copied library logic, clock-policy change or sound-data distribution.

## Evidence and boundaries

Repository evidence is at base `897f4a11d801ea639da51f2c7fd929d30d2514c4`, inspected 2026-11-04–05.
Below, **game** means our game C and its generated game assembly; **recorded** means the existing Redux
measurements documented in `docs/pc-port.md:1210–1270`; **proposed** means work still to do. Fresh original-
library observations are identified separately below. No native sound HLE or listening test was made.
The disc census was read-only and records only filenames, addresses, sizes and counts.

Numerical provenance throughout this study:

| Figures | Reproduction or source |
|---|---|
| Disc bank/sequence counts, sizes, fields, selected joins and score ticks/events | `tools/sound_census.py` output below; its extent/padding assertions fail on invalid layouts. Derived heads, durations and loop spans have formulas beside them. |
| Game call sites, masks, addresses, capacities and runtime clock/layout constants | The inline game/header/runtime references and named repository docs (`docs/psyq.md`, `docs/key-facts.md`, `docs/PLAN.md`, `docs/pc-port.md`). These describe the inspected base, not new library semantics. |
| Original-library call/return/voice/timing observations | Named local JSON/log traces beside each passage; earlier recordings name `docs/pc-port.md`. These are historical observations, not census output or new runs in this fix round. |
| Public format and SPU constants | The linked format notes and psx-spx pages in the corresponding sections. |
| Effort | Planning estimates marked not reproduced by the tool; day/hour/session allocations and sums are arithmetic, not measurements. |

The other two one-off metadata claims are explicitly marked not reproduced by the tool where they
appear: game-over command-table fields and the independent direct-call scan's range count.

Fresh runs used pinned Redux **6a5223a1** plus the repository patches and **OpenBIOS 0b0359a7**.
Two unmodified `redux_libsnd.py --frames 450` runs completed, reaching title,
menu, first stage and 450 live frames. Their JSON is byte-identical (SHA-256
`be6a60bb2572fe8d8190be9e61dab886ecb4dc334dfe141502b507f51bd4ffe7`), retained locally at
`build/pc/d9-baseline-{a,b}/libsnd.json`. Each records **5,576 calls: 2,978 game / 2,598 library**,
seven VAB opens, 634 body submissions (627 incomplete -2 returns and seven final IDs), and
634 completion waits returning 1. The documented scripted route to pass 7700 was also
remeasured: 54,844 calls (23,934 game), one successful SEP open/play, and 299 EOS results of 1. It
exercised 28 of the 36 game entry points, including one direct `SpuSetKey(0, 0xFF8000)`.
These pass-7700 counts name `build/pc/d9-sep-cadence/libsnd.json` as their retained trace.
The eight not exercised are `SsSeqOpen`, `SsSeqPlay`, `SsSeqClose`, `SsSepClose`, the two assumed stop
entries, `SsSetMono`, and `func_80070634`. No sound implementation is validated by these observations.
A **pass-11200** pair also passed with byte-identical JSON: 82,844 calls (37,934 game), 3,799 EOS
returns of 1, at `build/pc/d9-loop-all-managed-{a,b}/`. Its full call prefix equals the stock pass-10000
recording, which in turn equals pass-7700. The longer runs used a transient launcher to register the
frame and sound GPU listeners (`redux/frame_probe.lua:389`, `redux/libsnd_probe.lua:235`) with the
existing rotation helper (`redux/vsync_rotate.lua:1–10`). That helper documents the pinned event-stack
leak; earlier unmanaged long runs failed and were discarded as completed evidence. No tracked probe
code or guest state changed. This is original-library observation, not a native sound validation.

D8 fixes the public API boundary and black-box comparison method (`docs/PLAN.md:396`); D9 already excludes
an interpreter (`docs/PLAN.md:485`, `docs/PLAN.md:549`). Use public format/hardware descriptions and observed
results. Do not use SDK files, library disassembly as implementation material, Redux source, third-party
SDK reimplementations, or code from `ChrisNonyminus/mml1` (`docs/legal.md:9`, `docs/legal.md:34–46`). Keep
game assets, captures and traces under ignored local output paths; none belongs in a commit.

## What the game calls

The static census is **36 main-resident sound entry points, at 43 instruction call sites**: 32 named
entries / 37 sites in `docs/psyq.md:521–552`, plus four address-named entries / six sites in
`docs/psyq.md:482–490`. This includes **four libspu** entries; the other 32 belong to the sound/sequencer
boundary. All these direct calls are in main, with **zero direct sound-library calls from stage, SHL or SUPPORT**
in that census. LOGO separately calls three of the same API names at three sites
(`docs/psyq.md:698–701`): 46 sound call sites across the two executables, not 46 APIs.
An independent read-only scan of direct J/JAL targets within 1,147 linked main game-function ranges
(`build/us/main.elf`, excluding library text except the documented game pocket) reproduced all 36/43.
That earlier one-off scan's 1,147-range count is **not reproduced by the tool**; the named Psy-Q doc
independently supplies the 36/43 boundary census used by this study.
That scan checks the direct calls; the wider computed-call coverage remains the documented Psy-Q census.

Counts below are original instruction sites, not C statements or run-time invocations. Conditional C
branches can share one machine call, as with `SsSeqPlay`. File references abbreviated **S** mean
`src/main/game_80017618.c`; **A** means `asm/us/main/nonmatchings/game_80017618/`.

| Purpose | Entry points and site counts | Immediate game caller and evidence |
|---|---|---|
| Start and tick | `SsInit` 1; `SsSetTableSize` 1; `SsSetTickMode` 1; `SsStart` 1 | `Sound_init`, S:1411–1449; A`Sound_init.s:6`, `:11`, `:13`, `:103` |
| CD input setup | `SsSetSerialAttr` 1; `SsSetSerialVol` 2 | `Sound_init`, S:1432; serial volume also `Sound_mixer_step`, S:2030 |
| SPU environment | `SpuSetEnv` 1 | `Sound_init`, S:1446–1448, two-word mask/value record |
| VAB loading | `SsVabClose` 1; `SsVabOpenHeadSticky` 1; `SsVabTransBodyPartly` 1; `SsVabTransCompleted` 1 | `Cd_state_read_chunks`, S:2607, :2697–2702; A`Cd_state_read_chunks.s:468`, `:736`, `:755`, `:769` |
| SEQ player | `SsSeqOpen` 1; `SsSeqPlay` 1; `SsSeqClose` 2 | `Sound_command_start_sequence`, S:1851–1864; close also `Sound_command_start_sep`, S:1923 |
| SEP player | `SsSepOpen` 1; `SsSepPlay` 1; `SsSepClose` 2 | `Sound_command_start_sep`, S:1926–1938; close also `Sound_command_start_sequence`, S:1854 |
| Player control (assumed stop) | `func_80070114` 3; `_SsSndPlay_8007013c` 3 | SEQ/SEP replacement in `Sound_command_start_sequence`, S:1850–1853, and `Sound_command_start_sep`, S:1922–1925; all-slot operation `func_8001B33C`, S:2118–2120 |
| Playback status | `SsIsEos` 1 | `Sound_seq_slot_is_playing`, S:1518–1526 |
| Direct SE voice start | `SsUtGetVagAddr` 1; `SpuSetKeyOnWithAttr` 1 | `Sound_voice_start`, S:1733–1746 |
| Direct SE voice status/off | `SpuGetKeyStatus` 1; `SsUtKeyOffV` 1; `SpuSetKey` 1 | `func_8001A834`, S:1759; `Sound_key_off_voice`, S:2095; `Sound_key_off_voices_15_to_23`, S:2102 |
| Main/player volume | `SsSetMVol` 1; `func_80070634` 1; `func_80070694` 1 | `Sound_mixer_step`, S:2027, :2054, :2056 (SEQ/SEP player volumes respectively) |
| Stereo and allocation | `SsSetMono` 1; `SsSetStereo` 1; `func_80070974` 1; `SsSetReservedVoice` 1 | `Sound_mixer_step`, S:2045–2063 |
| Reverb | `SsUtSetReverbType` 1; `SsUtReverbOn` 1; `SsUtSetReverbDepth` 1; `SsSetRVol` 1 | `Sound_mixer_step`, S:2070–2081 |

`_SsSndPlay` in the census at `0x8007013c` is the symbol suffixed `_8007013c` in our game C. Do not
confuse it with another library entry of the same base name. The stop meaning of it and `func_80070114`
is the current caller-derived HLE assumption, not a recorded stop result (`docs/pc-port.md:1263`). The
volume pair and `func_80070974` retain address names; the latter is called before changing the
reservation (`docs/pc-port.md:1231`). Its reset interpretation is an
assumption in the current no-op stub (`src/pc/psyq/libsnd.c:285–290`); probe it while voices are active.
No renaming is proposed here.

There is **no direct game `SpuWrite`, `SpuSetTransfer*`, `SpuMalloc`, or `SpuSetVoiceAttr` call** in this
census. The raw voice route is `SpuSetKeyOnWithAttr`; DMA is hidden behind the VAB calls. Library-internal
calls are a different population: the recorded plain smoke has 2,598 `SpuSetKey` calls made by the
library, but no game call to `Sound_key_off_voices_15_to_23` (`docs/pc-port.md:1214`, `:1224`). HLE must supply those
effects without trying to replay them as additional game API requests.

### How a game event reaches those calls

The brief's `Sound_call` corresponds here to the still-address-named queue entry `func_8001A008`
(S:1475); it appends a 0x14-byte non-positional request. `func_8001A050` appends a positional request
(S:1495). The queue spans `Sound_command_queue` to `Effect_sprite_queue`: **24 records**, with a full queue dropping a
request. Title/menu code requests IDs such as 0x82 and 0x81 (`src/main/game.c:765`, `:967`), the text
command `Moji_cmd_8E_sound_request` requests the following halfword (`src/main/game_800485E4.c:5213`),
and stage actors use the positional entry, e.g. `src/ovl/st13/text.c:494`, `:499`.

The main loop `Game_run_frame_loop` calls `Sound_frame_step` after running the thread slots (`src/main/game.c:179–180`). That sound
step updates settings/fades, polls four players, dispatches requests through `Sound_command_handlers` using the top
two bits of `Sound_command_records[id * 4]`, and empties the queue (S:1536–1554). Its paths are direct SE
`func_8001A968` → priority/distance check `func_8001A834` → `Sound_voice_start`, SEQ `Sound_command_start_sequence`, and
SEP `Sound_command_start_sep`. The SE path walks 0x20-byte tone records and caps voice indices at 24 (S:1793–1814).

System initialization calls `Sound_init` (`src/main/game.c:231`). The CD supervisor/loader reaches
`Cd_state_read_chunks` for archive payloads (S:2440); it also invokes `func_8001B33C` when replacing the music
bank under its reload flag (S:2594–2600). Game-over setup calls the all-player operation and keys off
voices 15–23 before loading file 0x19 (`src/main/game_800155A4.c:802–805`). LOGO's separate
`Logo_system_init` only initializes sound and enables CD serial input; it has no SEQ/SEP player
(`src/logo/main.c:148–169`).

## Where the sound data lives

Files are selected by the **248-entry `{lba, size, first4}` table at 0x80082CD0**
(`docs/key-facts.md:21`, `tools/bootflow.py:2010–2026`). The loader reads by LBA, not by the original
Windows paths inside an archive (`src/main/game_80017618.c:2384–2393`). Those paths are useful labels,
not runtime files to ship separately. `CDDATA/DAT/*.BIN` contains sector-aligned chunks: 0x800-byte
header, payload, then a final sentinel. Type 5 is VAB, type 8 SEP; type 7 has a SEQ handler but is absent
from the 205 observed archives. Use the per-type strides in `docs/formats/archive.md:18–52`, rather than
generalizing the short header description in key-facts to every chunk type.

### Disc inventory

Reproduce the metadata census and the three-file join from the repository root after `make extract`:

```sh
.venv/bin/python tools/sound_census.py
.venv/bin/python tools/sound_census.py --check
```

The tool reads local inputs through `mmlarc.walk_archive`, `bootflow.read_file_table` and
`bootflow.parse_disc_xml`. It writes no files and prints only aggregate metadata and names, never
payload bytes or digest values. Controller/filter/flag outputs are deduplicated field IDs; sample
tables contribute only validation counts. DMA endpoints use the observed 64-byte rounding rule.
Joined VAB details give head/padded-head/body sizes, the archive-relative VB byte offset, requested
SPU byte base and tone-mode counts. SEP details give data slots and destination offsets; the
destination tally uses `slot@offset:load_count`. Each joined SEP has one line per physical sequence
(zero-based index): delta-tick total, resolution in ticks/quarter, header tempo in microseconds/quarter,
event and message counts, distinct bend/controller IDs, and CC99 start/end marker tick positions.
`notes` counts nonzero-velocity note-ons; `zero_offs` counts zero-velocity note-ons. `events` counts
each channel message and the end-of-track once, excluding the extra running-status/zero-off tallies.
Linear seconds are `ticks * tempo / resolution / 1000000`; these scores contain no tempo-change events.
CC99 marker positions are static metadata, not an executed-loop or EOS measurement.
`--check` compares the computed output with this expected block
(exit 0 = equal, 1 = metadata differs, 2 = missing/invalid inputs):

<!-- sound-census:expected -->
```text
archives=205
VAB occurrences=182 archives=92 paths=98 bytes=12512..343280
SEP occurrences=75 archives=75 paths=38 bytes=55..37235
SEQ occurrences=0 archives=0 paths=0 bytes=none
VAB head_bytes=3104..6688 body_bytes=9408..337104
canonical VAB=94 SEP=33 paths_with_multiple_contents=0
VAB programs=1..8 sample_count=1..35 version=7..7
VAB active_tones=5282 normal_tones=4389 reverb_tones=893 zero_modulation_tones=5282
tone_samples_in_bank_range=5282 outside=0
samples=2109 ADPCM_filters=5
sample_entries_at_1..count=182 entry0_zero=182
max_end=0x7e000 max_dma_end=0x7e020 logical_banks_in_ram=182 dma_banks_in_ram=182
ADPCM_filter_ids=0,1,2,3,4 flag_values=0,1,2,3,4,5,6,7
ADPCM_loop_flags start_blocks=3857 bit1_blocks=562248 end_blocks=3857
SEP sequences=125 per_container=1..4 open_equal=68 open_differ=7
SEP data_slots=0:74,3:1
SEP destinations=0@0x0:74,3@0xf000:1
score resolution=48..48 note_messages=156380 zero_offs=78190 programs=714 bends=898 controls=2377
score running_status=56911 EOT=125 peak_pairs=16 sequences_at_peak=14
bends center=740 noncenter=158 distinct=22
bends span=0..16383
controllers=6,7,10,11,99
cc6_values=127
loop_controls starts=113 ends=113 infinite_counts=113
restricted ST06_01.BIN requested=1 physical=2
restricted ST06_01B.BIN requested=1 physical=2
restricted ST06_04.BIN requested=1 physical=2
restricted ST0F_02.BIN requested=1 physical=2
restricted ST0F_02B.BIN requested=1 physical=2
restricted ST0F_02C.BIN requested=1 physical=2
restricted ST0F_02D.BIN requested=1 physical=2
oversized ST19_03.BIN chunk=0x3c800 name=t_tw04a.vab head=0x1a20 slot=2 spu_base=0x28000
file_table_entries=248
file 0x19 GAMEOVER.BIN LBA=1593 bytes=327680
  VAB chunk=0x4800 name=e_gover.vab bytes=126480
    bank_slot=3 head=4128 padded_head=6144 body_bytes=122352 vb_offset=0x6800 spu_base=0x28000
    programs=3 sample_count=6 active_tones=11 tone_modes=0:11 fine_tuned_tones=0
  VAB chunk=0x24800 name=m_gover.vab bytes=167072
    bank_slot=4 head=4128 padded_head=6144 body_bytes=162944 vb_offset=0x26800 spu_base=0x45df0
    programs=3 sample_count=5 active_tones=9 tone_modes=4:9 fine_tuned_tones=1
  SEP chunk=0x4e800 name=m_gover.sep bytes=314
    data_slot=0 offset=0x0 open_count=1
    sequence=0 ticks=614 resolution=48 tempo=571428 events=89 notes=38 zero_offs=38 programs=3 bends=3 bend_values=8192 controls=6 controller_ids=7,10 cc99=0 cc99_start_ticks=none cc99_end_ticks=none EOT=1
file 0x1d INIT_DAT.BIN LBA=1788 bytes=204800
  SEP chunk=0x30000 name=common2.sep bytes=3732
    data_slot=3 offset=0xf000 open_count=1
    sequence=0 ticks=1836 resolution=48 tempo=545454 events=1062 notes=514 zero_offs=514 programs=4 bends=18 bend_values=8192,12288 controls=11 controller_ids=6,7,10,99 cc99=2 cc99_start_ticks=300 cc99_end_ticks=1836 EOT=1
file 0x26 ST00.BIN LBA=2084 bytes=1024000
  VAB chunk=0x9e000 name=t_op01b.vab bytes=76928
    bank_slot=2 head=4128 padded_head=6144 body_bytes=72800 vb_offset=0xa0000 spu_base=0x28000
    programs=3 sample_count=21 active_tones=36 tone_modes=0:36 fine_tuned_tones=0
  VAB chunk=0xb2000 name=e_op01b.vab bytes=64960
    bank_slot=3 head=5664 padded_head=6144 body_bytes=59296 vb_offset=0xb4000 spu_base=0x39c60
    programs=6 sample_count=10 active_tones=34 tone_modes=0:34 fine_tuned_tones=12
  VAB chunk=0xc2800 name=m_op01b.vab bytes=202432
    bank_slot=4 head=4640 padded_head=6144 body_bytes=197792 vb_offset=0xc4800 spu_base=0x48400
    programs=4 sample_count=14 active_tones=19 tone_modes=0:3,4:16 fine_tuned_tones=8
  SEP chunk=0xf5000 name=m_op01b.sep bytes=14859
    data_slot=0 offset=0x0 open_count=2
    sequence=0 ticks=8882 resolution=48 tempo=400000 events=2596 notes=1275 zero_offs=1275 programs=10 bends=10 bend_values=8192 controls=25 controller_ids=6,7,10,99 cc99=2 cc99_start_ticks=2738 cc99_end_ticks=8882 EOT=1
    sequence=1 ticks=4727 resolution=48 tempo=400000 events=1570 notes=769 zero_offs=769 programs=7 bends=7 bend_values=8192 controls=17 controller_ids=6,7,10,99 cc99=2 cc99_start_ticks=887 cc99_end_ticks=4727 EOT=1
```
<!-- sound-census:end -->

**Read-only census:** sorted all 205 `extract/us/disc/CDDATA/DAT/*.BIN`, using existing
`tools/mmlarc.py:132–155` (`walk_archive`, `parse_header`, `stride_sectors`). Counted types and distinct
header paths; inspected only sound format metadata. These are occurrences, so repeated banks count
again. Declared size is header +4; sector padding is excluded.

| Data | Occurrences / archives / distinct paths | Logical sizes |
|---|---|---|
| VAB, type 5 | 182 / 92 / 98 | 12,512–343,280 bytes total; heads 3,104–6,688; bodies 9,408–337,104 |
| SEP, type 8 | 75 / 75 / 38 | 55–37,235 bytes; 1–4 embedded sequences by walking their length fields |
| SEQ, type 7 | 0 / 0 / 0 | No standalone disc example in this census; retain the game's API path |

**Container detail:** the stored type-5 payload is not a contiguous standalone VAB. VH starts after the
chunk's 0x800-byte header; VB starts at `round_up(head_size, 0x800)` within that payload. Both sections
are padded separately. All 182 payload sizes equal `round_up(head_size, 0x800) + round_up(body_size, 0x800)`;
all padding inspected is zero. The declared logical size excludes both pads. This follows the loader's
consumption of the last partial VH sector before it starts VB submissions (S:2690–2702).
For `ST00.BIN`'s `m_op01b.vab`, VH is 4,640 bytes but occupies 6,144 disc bytes; its VB starts at archive
+0xc4800, not immediately after VH. A packed logical VAB is the true VH bytes followed by the true VB
bytes. Follow that rule in independent fixtures; the game already supplies correctly positioned buffers
at the native API boundary.

Hashing these canonical logical resources gives **94 distinct VAB contents and 33 distinct SEP contents**;
different header paths can alias the same contents. No one header path has multiple contents in this
census. These identities use declared logical sizes, excluding sector padding.
All 182 bank occurrences report VAB version 7. Their 5,282 active tone records use only modes 0 (4,389)
and 4 (893); all sample numbers are in 1..the bank's declared sample count. The public format calls mode
4 reverberation, so deferring reverb is an explicit fidelity limitation, not an unused-feature shortcut.
The fields named `vibW`, `vibT`, `porW` and `porT` are zero in all 5,282 active tones.

For all 182 VABs, the chunk's declared size equals the VAB total-size field, the chunk's +0x18 field
equals the parsed head size, and the sample-size sum plus head equals total. Program counts are 1–8,
sample counts 1–35. For all 75 SEPs, walking records from byte 6 using each big-endian length at record
+9 ends exactly at the chunk's declared size. The loader's open-count metadata equals the physical
count in 68; seven have one requested sequence and two physically present (`ST06_01`, `ST06_01B`,
`ST06_04`, `ST0F_02`, `ST0F_02B`, `ST0F_02C`, `ST0F_02D`). Do not silently replace the game's count
with the physical count. Whether it intentionally exposes only the first sequence needs a trace.

### Sequence events and loops

A second read-only pass walked variable-length deltas, channel messages and the final meta event in
all **125 embedded sequence occurrences**: every walk ended exactly at its declared length. All use
48 ticks per quarter note. The event census is 156,380 note-on messages (78,190 zero-velocity note-offs),
714 program changes, 898 pitch bends and 2,377 control changes; 56,911 channel events use running status.
Only controllers 6/7/10/11/99 occur, and the only meta type found is end-of-track (125). This is syntactic
asset inspection, not an executed sequencer or proof of note/loop semantics. Occurrences include repeats
of the same assets, so these are not unique-song counts.
Of the bends, 740 are center resets and 158 are non-center; 22 distinct values span 0..16,383.
Keep a separate bend-accuracy case when expanding beyond the jingle.

CC99 occurs 113 times with value 20 and 113 with value 30; CC6 occurs 113 times, always value 127.
Public format research describes these as loop start/end and infinite loop count. Consequently a player
that merely reaches the file's final event will end most music incorrectly. That research also describes
SEQ tempo events without an SMF-style length and with meta running status; none occurs in this corpus,
so a generic MIDI parser working on these 125 scores is not proof it implements every SEQ event.
([loveemu's original format notes](https://loveemu.hatenablog.com/entry/20060630/PSX_SEQ_Format))
Keep three repeats distinct: the sample's ADPCM loop, a score's CC99 phrase loop, and the play API's
repeat count. Ending one does not necessarily end the others.

`tools/sound_census.py` prints `m_op01b.sep` sequence 0 with CC99 start/end markers at ticks 2,738
and 8,882, total 8,882 ticks, resolution 48 and tempo 400,000 microseconds/quarter. Arithmetic gives
`8882 - 2738 = 6144` loop ticks and `6144 * 400000 / 48 / 1000000 * 60 = 3072` nominal vsyncs;
the linear length is `8882 * 400000 / 48 / 1000000 * 60 = 4441` nominal vsyncs. These are static
lengths, not original-library EOS times. The completed longer route's named trace,
`build/pc/d9-loop-all-managed-{a,b}/libsnd.json`, observes 7,599 maintenance ticks after play
(`7599 / 60 = 126.65` nominal seconds), exceeding that linear length, while EOS stays 1 despite play
repeat count 1. Across one entire repeated loop, all 3,072 key-on mask positions match; 3,064 off/on-mask pairs
match, with `3072 - 3064 = 8` early key-off differences. This supports the internal-loop interpretation without
claiming identical pitches, envelopes or audio, or specifying every controller's behavior.

Concrete file-table join, using `tools/bootflow.py:2010–2026` against this worktree's EXE and disc XML:

| Table index / archive / LBA / file bytes | Sound chunks (offset of archive chunk header; logical asset bytes) |
|---|---|
| 0x19 / `GAMEOVER.BIN` / 1593 / 327,680 | +0x4800 `e_gover.vab` 126,480; +0x24800 `m_gover.vab` 167,072; +0x4e800 `m_gover.sep` 314 |
| 0x1d / `INIT_DAT.BIN` / 1788 / 204,800 | +0x30000 `common2.sep` 3,732 |
| 0x26 / `ST00.BIN` / 2084 / 1,024,000 | +0x9e000 `t_op01b.vab` 76,928; +0xb2000 `e_op01b.vab` 64,960; +0xc2800 `m_op01b.vab` 202,432; +0xf5000 `m_op01b.sep` 14,859 |

These are basenames of header paths under `..\sound\moto\se\vab\` and `..\sound\moto\se\seq\`;
payloads begin 0x800 bytes after the listed header offsets. The census command above reproduces
this join without extracting or committing new payload files.

### Public formats

Public description: VAB combines VH (bank header) and VB (sample body); VB stores raw SPU ADPCM without
per-sample VAG file headers. VH has a 32-byte header, 128 16-byte program records, 16 32-byte tones per
program, and 256 halfword sample lengths in eight-byte units. SEQ uses `pQES`, version 1, resolution,
tempo, meter and MIDI-like events from offset 0x0f. SEP shares the signature but uses a two-byte version
0 and records from +6; each has ID, resolution, tempo, meter, a big-endian length at +9, and events at
+0x0d. End-of-track is a MIDI-style meta event. These public notes contain uncertainties; validate byte
order, running status, loops and controllers against observed playback.
([psx-spx formats](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-file-audio-sample-sets-vab-and-vhvb-sony),
[SEQ/SEP](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-file-audio-sequences-seqsep-sony))

### Bank RAM and SPU RAM

For this game's banks the measured formula is `head = 0xA20 + 0x200 * ps`, taking the stored `ps`
directly, not adding one despite the public page's uncertain count wording. The prior seven recorded
opens cover only 3–7 programs / 4,128–6,176-byte heads (`docs/pc-port.md:1244`); the full-disc census
above extends that range. **One head is 0x1a20 bytes**, `ST19_03.BIN` +0x3c800 `t_tw04a.vab`, slot 2,
SPU base 0x28000. This exceeds the usual **0x1820 slot stride** by 0x200. It is an observed load layout,
not permission to clamp the head or invent a separate array object. Probe its lifetime and the next
slot's use before deciding whether native bank state can ignore that overlap.

The game keeps five bank records at `D_800C1CC8` and copies VH to `VAB_AREA + slot * 0x1820`
(`include/memmap.h:155–158`, S:1437–1439, :2592). The requested SPU base comes from chunk +0x14;
head bytes come from +0x18. After copying VH it opens the head and submits VB in 0x800-byte ring-buffer
parts (S:2684–2703). The sample base is an SPU byte address, not a native pointer. Maintain a separate
512 KiB sample-memory model, transfer bounds, and per-bank sample offsets. In `ST00.BIN`, bank slots
2/3/4 request bases 0x28000 / 0x39c60 / 0x48400 respectively; VB sizes are 72,800 / 59,296 / 197,792.
Keep the bank length, submitted buffer size and actual DMA write length separate; see the final-part
measurement below. Padding is not another declared sample, but some of it does reach SPU RAM.
Fresh snapshot observations through the pinned emulator's public diagnostic API compared each of the
seven completed banks with its correctly aligned disc VB: **all seven were byte-equal at the requested
SPU base**, with lengths 143,856 / 337,104 / 72,800 / 59,296 / 197,792 across the five distinct loads.
Three `SsVabClose` calls left their recorded SPU RAM spans byte-equal before/after: closing a bank did not
erase that memory in these cases. Only the SPU RAM field was decoded transiently; no savestate or asset
bytes were written. Comparisons and hashes are in `build/pc/d9-spuram-aligned/emulator.log`; its original-
library call JSON remains identical to the uninstrumented baseline. An initial expected-body check that
incorrectly included VH padding failed, exposing the container rule above; it was corrected and rerun.
All 2,109 nonzero sample-length entries across the bank occurrences are multiples of 16 bytes, at
table indices 1 through the declared sample count (entry 0 is zero). Every requested base plus logical
body fits within 512 KiB; the largest logical end is 0x7e000. Applying the observed 64-byte DMA rounding
below makes the largest write end 0x7e020, still within RAM. This bounds transfer/address fixtures without
assuming that every collection of banks can coexist, or that every reverb workspace fits above them.
`tools/sound_census.py` prints filter IDs 0–4 and the ADPCM flag IDs, plus counts of blocks with
loop-start bit 2, bit 1 and end bit 0 set. Its `bit1_blocks=562248` counts every block with bit 1 set;
that bit requests repeat only together with the end bit, so it is not a count of executed repeats
or repeat endpoints (public [SPU flag description](https://psx-spx.consoledev.net/soundprocessingunitspu/#spu-adpcm-samples)).
This is a static census, not a trace of which blocks execute. It still rules out a decoder that
only understands a single filter or assumes every sample is a one-shot PCM buffer.
Linear score walks peak at 16 simultaneously active channel/key pairs in 14 of the 125 sequence
occurrences. This counts note messages, not sounding SPU voices: tone selection, layering, release tails
and allocation policy change the latter. It provides a concrete stress case for the reservation request
of 15; a mixer must not assume every active note always receives an available voice.
In the completed music route, the maintenance key-on and key-off masks each OR to 0x7fff: voices 0–14.
That complements the game's raw all-off mask 0xff8000 for voices 15–23. Preserve this observed partition;
the choice of which note loses under pressure still needs a targeted allocation trace.

### Sequence RAM and direct effects

The existing native boundary uses host pointers for VAB head/body and table buffers
(`include/psyq/libsnd.h:17`, `:35–36`), but stored 32-bit PS1 addresses for SEQ/SEP opens (`:52–57`).
Preserve those prototypes and translate each input accordingly; SPU sample bases are a third address space.

Sequence bytes stay in main RAM at `SEQ_AREA` (0x8013B000) plus chunk offsets. Distinguish the data lookup
at `D_80098AD0` from the four eight-byte player slots at `Sound_player_slots`: `Sound_find_sequence_slot` scans **five**
data records (S:1575–1584), although initialization resets only four IDs (S:1441–1444). The actual 75
SEP loads use data slot 0 (74) or 3 (one); the latter is `common2.sep` at offset 0xf000, while all slot-0
loads use offset zero. Do not infer a fifth player or silently shorten that lookup from a source comment.
Type 7 takes its destination
offset from +0x14, type 8 from +0x18; type 8 also saves its count from +0x14 (S:2613–2630,
:2705–2745). SEQ/SEP HLE reads those RAM bytes and the selected bank; it must not load files by name or
treat sequence bytes as PCM. `SsSetTableSize(_, 4, 4)` is the actual capacity request.

Direct SEs bypass the sequence parser: the game reads tone volume, tuning, ADSR and sample number,
computes stereo volume/distance and pitch, and submits a 0x40-byte voice-attribute block with mask
0x60093 (S:1710–1746). Only enabled fields are initialized. An HLE must honor the mask, without reading
the unused padding/fields. `SsUtGetVagAddr` must return the bank's actual sample address, replacing the
current zero assumption. The original head rewrite changes 534–584 bytes in program records; recorded
game reads are seven loads per sound start, all in unchanged tone records (`docs/pc-port.md:1246`).
This supports retaining original VH bytes for the measured paths; it does not prove other stages never
read rewritten fields. Account for existing RAM comparison exclusions before changing that behavior.
Keep the game's `Sound_calc_volume` and `Sound_interpolate_pitch_ratio` results: direct SE attributes already contain the
computed attenuation, mono/stereo levels, SE gain and pitch (S:1599–1668, :1696–1703, :1737–1744).
Repeating those calculations inside libspu HLE would apply game logic twice. Sequenced notes still need their
own MIDI/channel-to-voice mapping above the common renderer.
The runtime's present `SpuVoiceAttrHead` is only eight bytes (`include/psyq/libspu.h:11–22`), while the
game's private attribute record is 0x40. Before a real HLE reads more fields, agree one shared declaration
from the observed layout and check its size/offsets; the two-word stub interface is not a complete voice
contract. Preserve mask-based reads of initialized fields.

## Contracts, clocks and failure modes

### Bank return values and transfer length

The two D-M7 recorded contracts remain mandatory (`docs/PLAN.md:544`):

1. `SsVabOpenHeadSticky` returns the accepted VAB ID. The loader stores it; all seven recorded opens
   returned their IDs (0, 2, 3, 4). Failure handling beyond those opens is unmeasured.
2. `SsVabTransBodyPartly` returns **-2 while incomplete, then that ID**. Across the recorded seven
   opens there are 634 submissions, each 0x800 bytes; per-body counts are `ceil(body / 0x800)`
   (`docs/pc-port.md:1236–1244`). Returning the ID immediately would skip payload sectors and change
   staging RAM. Never finishing would keep the archive loader in its bank substate.

**Final-part bytes:** passive DMA4 register observations on all seven loads show a 16-word block size
and `ceil(remaining / 64)` blocks, even though the game submits 0x800 bytes. For the 72,800-byte bank,
the last 1,120 logical bytes produce a 1,152-byte DMA. In the three ST00 banks, the first 32 bytes beyond
the body became zero while all later tail bytes stayed unchanged. Copying the whole submitted sector,
or only the logical remainder, would both differ. Preserve the logical bank length and return counts,
but copy the observed rounded transfer span from the supplied buffer. Validate other boundary lengths
before generalizing this rule. The completed passive run has baseline-identical API JSON and no observer
errors (`build/pc/d9-tail-detail/emulator.log`); snapshots remained transient.

`SsVabTransCompleted(1)` follows every part; it waits for that transfer, not for the entire bank. The
recorded result is 1 and the game ignores it (S:2702). A synchronous native copy is a reasonable first
design: copy bytes before returning, preserve the partial-bank count, and do not retain the reused ring
pointer for an audio thread. Emulated DMA bus cycles are unnecessary unless a trace exposes their effect;
the waiting/callback order still needs comparison. There is **no game-installed sound transfer callback**
in the census. CD callbacks and the ring consumer must remain able to progress.
The stock sound trace logs phase counts, not per-call cycle timestamps (`redux/libsnd_probe.lua:180`,
:235–243). This study supplemented it with passive CLI Lua observers using `PCSX.getCPUCycles()`, as
our CD/card probes do (`redux/libcd_probe.lua:7`, `redux/libcard_probe.lua:237–245`). All 634 observed
completion calls returned 1 but took **156–9,151 CPU cycles, median 5,468** (about 0.161 ms:
`5468 / 33868800 * 1000`, using the CPU clock in `docs/emulator.md:348`). These are
call-entry-to-return durations, not isolated hardware DMA latencies.
The instrumented baseline's stock JSON is unchanged. Logs: `build/pc/d9-cadence/emulator.log`;
the completion return site is the game call +8 (`asm/us/main/nonmatchings/game_80017618/Cd_state_read_chunks.s:769`).
If waits change a visible boundary, schedule completion in virtual time; equal return counts alone do
not establish timing equivalence for an instantaneous copy.

### Results that control gameplay

Most setup/gain functions are void; their logged `v0` is a leftover register, not a native return
requirement (`docs/pc-port.md:1230`). Compare declared results and observable effects.

Other result-bearing contracts matter beyond boot:

| Contract | Evidence and consequence |
|---|---|
| SEQ/SEP access number; -1 means failed open | Stored in player halfwords; -1 skips play and fade/command updates (S:1857–1868, :1930–1940). One recorded `SsSepOpen(0x8013B000, 4, 2)` returned 0. Lowest-free allocation/shared SEQ table is still an assumption (`docs/pc-port.md:1253–1262`). |
| `SsIsEos` is nonzero while active, zero at end in the game's use | Polled through `Sound_seq_slot_is_playing`; its result becomes the slot's played byte (S:1544), suppressing duplicate starts (S:1913). Recorded 1 for 299 frames, and 4,516 in the longer path (`docs/pc-port.md:1253–1254`, `:1264`); natural completion is absent from those probes. Game-over step 4 waits for zero or Start (`src/main/game_800155A4.c:821`, `:889`). A late/never end stalls it; an early end skips music/waits. |
| `SpuGetKeyStatus(mask)` | Compared specifically with 1 to protect a higher-priority voice (S:1763, :1778). Recorded scripted values include 0, 1 and 3; a last-key-on bit alone cannot model all of them (`docs/pc-port.md:1241`, `:1268–1270`). Define key/release/envelope status from probes, not just whether PCM is nonzero. S19 (R2 `r2_ks`): the written key × ENVX, 1/3/2/0, the mask's lowest voice, -1 for 0 ("R2 fixture observations"). |
| `SsUtGetVagAddr` | Result goes into the raw voice attributes (S:1740). All 92 calls (4 plain + 88 scripted) in `build/pc/d9-baseline-a/libsnd.json` and `build/pc/d9-sep-cadence/libsnd.json` equal `requested_base + 8 * sum(size_table[0 .. sample_number-1])`, for observed sample numbers 8, 9, 10, 11 and 25. The argument is the VAG number from tone +0x16, not a tone-record index; results are SPU byte addresses. First/last and invalid-index cases still need fixtures. |
| Volume, reverb, reserved voices | Side effects matter; most results are ignored. Reservation request is 15, returned 15, not a polled success flag. Reverb type returns were 0 and 2 (`docs/pc-port.md:1233–1235`). Preserve the game's reservation partition for its direct SE voices. |

The completed passive route also constrains **queued key-off**: all four `SsUtKeyOffV` requests for
voices 22/23 were followed by actual key-off port writes on the next maintenance pair, roughly 553,000
CPU cycles later (`553000 / 33868800`, about 0.016 seconds). No earlier key-off writes were observed in those intervals. Keep the
library request separate from its SPU write; immediately clearing voice state at the API call would
move that boundary. All 88 direct-voice sample-start registers, converted from eight-byte units,
also equaled their supplied byte addresses. These are observed cases, not a complete status truth table.
Timing and address logs are in `build/pc/d9-bounded-observer/emulator.log`, whose pass-10000 API JSON
equals its unmodified control (73,244 calls).
An additional pass-7700 snapshot run preserved identical API JSON but did not establish an envelope
oracle: MMIO-file ENVX was zero at all 88 status calls, and the snapshot envelope field did not map
uniquely to the returned status (`build/pc/d9-envelope-snapshot/emulator.log`). Isolated on/off/release
fixtures are still needed; do not assign status 3 a meaning from those field names alone.

### Two clocks, one timeline

The game sets `SsSetTickMode(1)` then `SsStart` (S:1417, :1449). The intended
NTSC sequencer cadence is nominally 60 ticks/second, alongside vsync, independently of how often the
game frame loop runs. Fresh timing observations constrain the normal order: in 450 live vsyncs there
were 450 game frame callbacks followed by 450 off/on maintenance pairs. Callback-to-off was 5,064
CPU cycles; off-to-on was 76. The scripted playing scene gives 599 such pairs after `SsSepPlay`, with
callback-to-off varying 4,449–18,726 cycles as work varies and off-to-on still 76. Thus schedule the
sequencer/voice update after the game vsync callback and before the following game-loop sound poll;
do not model the measured CPU instruction counts as mandatory native delays. These observations
(`build/pc/d9-{cadence,sep-cadence}/emulator.log`) do not establish masked-interrupt/coalescing behavior
or prove the console's exact frequency. The library maintenance callers were recorded by return
addresses 0x80072990 / 0x800729b0, separate from raw-attribute key-ons at 0x8006a9d4.
The current `SsSetTickMode` only records its argument (`src/pc/psyq/libsnd.c:308`), and `SsStart` installs
no sequencer. Do not mistake the game's once-per-frame command/volume pass for the missing library tick.

The game also owns a separate **30 sound-pass reverb delay**: `Sound_mixer_step` sets type/on, sets its
counter to 0x1e, and applies depth/output volume only after the following 30 decrements (S:2067–2084).
Keep that logic in the game. An HLE adding its own delay would defer the change twice;
converting those game passes to fixed seconds would also ignore the frame pacing chosen by the game.

Use virtual time, not SDL device callbacks, to advance sound state. The runtime clock is 9,000 ticks/s,
with one vblank every 150 ticks and CD delivery before game vsync callbacks
(`src/pc/runtime/clock.h:8–20`, `:46–65`). The game can request two vsyncs per frame, e.g. game-over
(`src/main/game_800155A4.c:796`); tying the sequencer to frames would then halve its speed. Probe how the original
tick behaves across `StopCallback`, critical sections and coroutine waits; add a sound scheduler hook
without replacing `VSyncCallback(Frame_vsync_cb)` (`src/main/game.c:239`). Decide explicitly whether a
suppressed interrupt coalesces sequence ticks while sample rendering continues; the clock's current
game-callback rule is not proof of libsnd's rule.
In particular, the existing vblank observer is skipped when callback handling is disabled
(`src/pc/runtime/clock.c:83–90`); it is not by itself an always-running audio clock. Rendering must advance
with model time even when game callbacks are suppressed, with the sequencer's interrupt behavior modeled
separately once observed.

The software SPU needs 24 voices, 512 KiB RAM, 44,100 Hz output, SPU ADPCM (16-byte blocks / 28 samples),
pitch and looping, ADSR, interpolation and reverb. XA has a different block packing and bypasses voice
allocation; its decoder cannot be dropped in as a VAB decoder.
([psx-spx SPU](https://psx-spx.consoledev.net/soundprocessingunitspu/))
Proposed scheduler: timestamp API writes, advance rendering to each event, then apply it. Preserve
fractional sample time: 44,100/9,000 = 49/10 samples per model tick; 44,100/60 = 735 per nominal vblank. Sequence
tempo/resolution needs its own fractional accumulator. Wrong rounding accumulates drift; wrong event
order loses an attack or changes EOS/status at a frame boundary. Exact console NTSC timing differs
from the runtime's chosen 60 Hz; document and compare that existing approximation rather than silently
altering the whole clock in D9.
The native model does not charge PS1 CPU cycles for each C instruction. Mixed-output comparisons
need measured onset tolerances as well as sample-value error; event/frame parity alone is insufficient.

XA decoding/output already exists: `src/pc/cd/xa.c:171–206`, SDL queuing in
`src/pc/xaplay/xaplay.c:85–107`, and the existing listening result in `docs/pc-port.md:55`.
That proves an XA player, not a combined game sound mixer. The sink's `out` callback already receives
`CdMix`-processed stereo (`xa.c:197–201`); feed that into the shared output with serial enable/volume,
master gain and reverb routing. Do not apply `CdMix` twice or add a global mono conversion over the
game's separate CD/direct-SE mono handling (S:1615–1623, :2031–2045). Sequencer mono behavior still needs
comparison. Convert XA's rate to the common mix rate before adding voices; the standalone player's SDL
conversion alone cannot mix them. Buffering must not move the game's observable virtual-time events.

### Fixture observations

Original library in Redux (SCPH-7001, `tools/pc/redux_libsnd_fixtures.py`, m7-sndprobe2). The fixtures run while the
game holds the New Game menu. They use the EXE's own `SsSeqOpen`/`SsSeqPlay`/`SsSeqClose`/`SsIsEos`/
`SpuGetKeyStatus` and one 39-byte synthetic SEQ (`tools/pc/seq_build.py`). The SEQ uses resolution 480 and tempo
500000, and plays two 240-tick notes, each followed by a 240-tick gap, so 960 ticks make one pass. Its notes use
note 60 on program 0 of the game's VAB 0 (16 tones). `t` counts vblanks from the `SsSeqOpen` and `SsSeqPlay`
calls (t=0). The game calls `VSync` every second vblank, so injected calls land on even `t`. The whole set ran twice,
81 s per run; every row agreed between the runs, frame for frame. Figures: `build/pc/libsnd-fixtures/figures.txt`
(local).

| Q | Fixture (frames) | Answer | Runs agree | Used by |
|---|---|---|---|---|
| a | `a_rep1` (90): `SsSeqPlay(acc,1,1)`, close at 90 | voice 0 on 2, off 16, on 31, off 46, off 61; `SsIsEos` 1 at 0, 0 at 60; close at 90, key-off at 91 | 2/2 | S10 |
| a | `a_rep2` (180): `SsSeqPlay(acc,1,2)`, close at 180 | on 2, 31, 61, 91; off 16, 46, 76, 106, 121; `SsIsEos` 0 at 120; no key-on after 91; close at 180, key-off at 181 | 2/2 | S10 |
| a | `a_rep0` (150): `SsSeqPlay(acc,1,0)`, close at 150 | on 2, 31, 61, 91, 121; off 16, 46, 76, 106, 136; `SsIsEos` stays 1 through 150; key-off at 151 | 2/2 | S10 |
| b | `b_pause` (120): play at 0, `SsSeqPlay(acc,0,1)` at 8, `SsSeqPlay(acc,1,1)` at 38, close at 120 | a mode-0 experiment (not shown to pause): after the mode-0 call, key-off 10 and `SsIsEos` 0 at 10; key events go on: on 16, off 31, on 46, off 61, on 76, off 91, off 106, off 121; after the mode-1 call, `SsIsEos` 1 at 38 and 0 at 106; `SsSeqPlay`@8 left v0=3 (void call: not a result). Pause/resume unresolved: the key-on at 16 comes before the mode-1 call | 2/2 | S10 |
| b | `b_close` (60): close at 8 | key-off at 9; no voice-0 key-on through 60; `SsIsEos` 1 at 0 only | 2/2 | S10, S11 |
| b | `b_stop` | dropped: `SsSeqStop` is not linked in the EXE | — | S10 |
| c | `c_ks` (90): `SpuGetKeyStatus` + voice ENVX each frame | voice 0: t=2 v=3 ENVX 0x0000; t=4 v=1 0x7fff; t=16 v=2 0x3fff; t=18 v=0 0x0000; t=32 v=1 0x7fff; t=46 v=0 0x0000 (v=2 not seen); `SsIsEos` 0 at 60 | 2/2 | S8, S11 |
| d | `d_tick` (90): `SsSeqCalledTbyT` skipped for vblanks 9–18 (10), `_SsTrapIntrVSync` still runs | ticks: 1–8 one call per vblank, 9–18 none, 19–92 one; keys vs `a_rep1` +10 exactly: on 2, off 26, on 41, off 56, off 71; `SsIsEos` 0 at 70; no catch-up | 2/2 | S10, S7 |

The game's own voice 17 (0x020000) keys on during every fixture (e.g. t=20 and 58 in `a_rep1`), on the same frames in both runs but on
different frames in each fixture. It is not attributed: probably menu sound, not checked.
`_SsSeqCalledTbyT_1per2` was never called (0 per vblank). `d_tick` suppresses the library call only, not the
interrupt; so the sequence position counts `SsSeqCalledTbyT` calls, and whether a masked vblank drops that call stays
a property of the PC clock (S7).

### R2 fixture observations (S19)

`nice -n 10 .venv/bin/python tools/pc/redux_libsnd_fixtures.py --r2 --runs 2 --dwell 3000 --out build/pc/libsnd-r2`
(m7-sndfix2 r1, 2026-11-10; SCPH-7001; 91 s per run, 193 s in all; both runs agreed on every line, and a trial run
before them on every line but the run count). Figures: `build/pc/libsnd-r2/figures.txt` (local). The fixtures are listed in
`tools/pc/libsnd_r2.py`.

**How the fixtures are built.** As in the S2 batch above, the probe injects calls at the game's `VSync` entry while
the game holds the New Game menu. There is no synthetic VAB. Sound RAM and the bank table have no free slot, so each
fixture uses the menu's open VAB (id 0, program 1: 16 tones on keys 60..75; program 2: 13 tones on keys 60..72).
Before the fixture starts, the probe writes the public header fields the fixture asks for into the VAB header in RAM:
tone volume, pan, priority, bend range and ADSR; program volume and pan; bank volume and pan. It logs the old values and
writes them back at the end. "Neutral" means volumes 127 and pans 64 at all three levels, the menu's ADSR 80FFh/1FC0h,
and tone priority 0. Each fixture's SEQ is synthetic and is built by `tools/pc/seq_build.py` (`build_timed_seq`, 14-bit
bends). It is copied to the scratch region at +120h and played by the EXE's own `SsSeqOpen`/`SsSeqPlay`. The probe
records:

- every SPU volume, pitch, key, EON and global register store, with its frame;
- each injected call's return value;
- each voice's ENVX beside each `SpuGetKeyStatus`.

One finding came from the method itself. The sticky open (`SsVabOpenHeadSticky`) reads the header in place: every
poke took effect at the next key on. Native copies the header at the open, so a game write to an open header would
differ. No game write was seen, and none is in scope.

| fixture (frames) | how it is built | what was recorded | answer |
|---|---|---|---|
| `r2_ks` (90) | `SsUtKeyOnV` on voices 0..2; `SsUtKeyOffV`; `SpuSetKey(1/0/2)`; `SpuGetKeyStatus` on single voices and masks 3h, 6h, 5h, 0 | v0 3 at the call frame (ENVX 0); v1 1 (ENVX 3FFFh); 2 through the release (3A3Fh..00CFh), 0 at ENVX 0; masks 3h → 3, 6h → 2, 5h → 3, 0 → -1; SsUtKeyOffV: 1 in its frame, 2 after the next tick; `SpuSetKey(1)` → 3 at once, (0) → 2 at once; `SpuSetKey(2)` wrote no key, status 1 | status = written key × ENVX: 1 on/>0, 3 on/0, 2 off/>0, 0 off/0; the lowest voice of a mask; -1 for 0 [M] |
| `r2_pair` (90) | pairs in one frame on voices 4..9: SsUtKeyOnV+SsUtKeyOffV, the reverse, SsUtKeyOnV+`SpuSetKey(0)`, SsUtKeyOffV+`SpuSetKey(1)`, SsUtKeyOnV twice | on+off: no key on, the off at the next tick; off+on: the on only; on+SpuSetKey(0): the off at once **and the on at the next tick**; off+SpuSetKey(1): the on at once **and the off at the next tick**; twice: one key on, the second call's registers; the registers at the tick even when the key on was dropped | SpuSetKey never touches libsnd's queue [M] |
| `r2_hold` (100) | SsUtKeyOnV on v0, then 15 score notes in one tick (limit 15), SsUtKeyOffV at 38 | the score takes v1..v14, and the 15th note takes v0 (mask 7FFFh at t=6); SsUtKeyOffV keys off the score's note | no hold: rule 1 passes over the voice, rule 2 may take it [M] |
| `r2_over` / `r2_over2` (50) | 17 notes on 15 voices in one tick / 15 notes, then 2 one tick later | the 16th note takes v0, the 17th v1 (both runs; pitches); `r2_over2`: v0 and v1 too, the originals' releases find no voice (off 7FFCh) | the age tie-break is the order of key ons [M] |
| `r2_prio_a/b/c` (50) | program 1 on v0..7 and program 2 on v8..14 at priorities 10/0, then all 10 with a priority-0 newcomer, then 0/10; a second note 10 frames later | a: v8, then v9; b: the newcomer is dropped (no key); c: v0, then v1 | an equal priority may be taken, a higher one is protected, the lowest goes first [M] |
| `r2_mono` (110) | CC10 0/127/32 notes in stereo, after `SsSetMono`, after `SsSetStereo`; a note held across both calls | no register store at either call; the same volumes in mono and stereo (3FFFh/0, 0/3FFFh, 3FFFh/1082h); the held note untouched | SsSetMono records only [M] |
| `r2_gain`, `_t`, `_p`, `_b` (104, 20) | one note per row: velocity, CC7, CC11 (16 rows); tone, program, bank volume 100 | vel 100 → 27ADh, 64 → 1040h, 32 → 410h, 1 → 1; CC7 and CC11 alike; (100, 100, 127) → 1823h; (64, 64, 64) → 108h; (100, 64, 100) → 625h; volume 100 at each level → 27ADh, (64, CC7 100) → 625h | squared: a = vel·CC7/127, level 129·a, × CC11, bank, tone, program /127 truncated, register level²/16383 [M]; the first note with no controller: CC7 127, CC10 64, CC11 127 [M] |
| `r2_svol` (96) | `func_80070634` (127/100/64/0/1/200/-1 per side) and `func_80070694` under a held note (velocity 100) | 100 → 1899h, 64 → A12h; 200 and -1 → 27ADh (127); (0, 100, 50) → 1899h/625h; stored at the next tick | a factor per side inside the square; above 127 (unsigned) → 127 [M] |
| `r2_pan`, `_t`, `_p`, `_b` (100, 38) | CC10 at 13 values; then tone pan 32, program pan 96, bank pan 32 with CC10 0/32/64/96/127; CC10 0 and 127 sent to a held note | CC10 1 → R 4, 16 → 420h, 32 → 1082h, 48 → 2525h, 63/64 → 3FFFh, 65 → L 3DF9h, 80 → 239Dh, 96 → F7Eh, 112 → 3A0h, 126 → 4, 0/127 → 0; tone 32 + CC10 32 → R 442h; program 96 + CC10 96 → L 3C0h; bank pan: no effect; CC10 0 to a held note → R 2 (level 12900) | each of CC10, tone pan and program pan scales the opposite side by p/63 (below 64) or (127−p)/63 (above), before the square; the bank pan is unused; a held note takes CC10 0 as 1 [M] |
| `r2_bend`, `_s` (70, 24) | pbmin 12/pbmax 2, then 2/12; a held note (centre 78, fine 57: 5CDh) bent to 0, 1, 80h, 1000h, 1FFFh, 2000h, 2001h, 2080h, 3000h, 3F80h, 3FFFh, 2000h; then a note keyed on a channel bent to 3FFFh | 2E6h, (none), 2EEh, 41Ah, 5BDh, 5CDh, (none), (none), 625h, 683h, (none), 5CDh; swapped: 0 → 52Bh, 3FFFh → B9Ah; the new note: 5CDh | MSB only: (m−64)·down·128/64 or (m−64)·up·128/63 in 1/128 semitone, added to the tone's fine before the table; a new note starts unbent [M] |
| `r2_vol` (86) | `SsSetMVol`, `SsSetSerialVol(0)`, `SsSetRVol`, `SsUtSetReverbDepth` at (0,0), (1,1), (2,2), (3Fh,40h), (41h,7Eh), (7Fh,7Fh), (80h,FFh), (7FFFh,−1); `SsSetSerialVol(1, 40h, 7Fh)` | MVol v·81h in 15 bits: 80h → 4080h, FFh → 7Fh, −1 → 7F7Fh; Serial v·102h with v above 7Fh taken as 7Fh: 7Fh → 7FFEh, −1 → FEFEh; input 1 writes the external volume (4080h/7FFEh); RVol and ReverbDepth v·7FFFh/7Fh in 16 bits: 80h → 8101h, FFh → 100h, 7FFFh → 0 | the three scales [M]; the game writes the main volume back to 3FFFh each frame |

**Where the recordings contradict what was assumed (the recording wins).**

- `SpuGetKeyStatus` has four states, not one key bit. The S8 reading ("ENVX 0 with status 1" in the game runs) came from a
  register file that did not hold the live envelope.
- `SsUtKeyOffV` does not drop the status at the call; it drops when the key off is written.
- `SpuSetKey(0/1)` does not cancel libsnd's queued request.
- There is no `SsUtKeyOnV` hold, and its registers wait for the tick.
- The sequencer's gain is squared, not linear (`SsUtKeyOnV`'s gain is linear: 1625 and 7313 at tone 16/72, bank 100).
- The pan law is per source and multiplies, where native added the pans and clamped them.
- The bend is quantised by the tone table, where native scaled the pitch exponentially.
- The sequence volume maps -1 to 127, where native clamped it to 0.
- The CD input scale gives 7FFEh at 7Fh, not 7FFFh.
- `SsSetMVol` and `SsSetRVol` do not clamp.

**Left [A] or noted.**

- `SpuSetKeyOnWithAttr`'s same-frame drop of a queued off was not called by any fixture. `r2_pair` argues against it.
- The order of the gain's truncations past "bank before tone" is not measured (±1 LSB).
- The CC10-0-as-1 rule was seen for CC10 updates only.
- The library also re-volumes and re-pitches released voices still tied to a channel (voices 1..7 in `r2_pan`, `r2_mono` and
  `r2_bend`). Native updates only sounding notes; nothing audible was seen to depend on it.
- Native applies a sequence volume change at the call; the original applies it at its next tick.
- `func_80070634` returned 1 once, after the score's notes had ended (t=84 of `r2_svol`); this is not followed.

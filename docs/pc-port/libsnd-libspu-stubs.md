## libsnd/libspu stubs

M7 task `m7-sound` (study `.team/m7-design-r1-report.md` C.4, C.5 items 1 and 4, Decision 3; the user chose option (a): API-boundary stubs, no audio). `src/pc/psyq/libsnd.c` and `src/pc/psyq/libspu.c` (two files: the headers and the library's own split are the same; one holds the bank state, the other four SPU calls) are in `libpcrt.a`; the shared record is `src/pc/runtime/snd.h` (private to the runtime and its tests: per call a count and the scalar arguments of the latest call, `pc_snd_reset`, the reserved-voice count and the bank table's state for the tests). Prototypes: `include/psyq/libsnd.h` (existing; **two hunks added**: `s32 SsUtGetVagAddr(s16 vab, s16 vag)` and `void func_80070974(s32 arg0)`, with the types `src/main/cd_loader.c` declares locally, and `SsVabTransCompleted` now returns `s16`: the original's `v0` was 1 and the game ignores it, so no PS1 codegen changes: `make check` is the proof) and the new `include/psyq/libspu.h` (`SpuSetKey`, `SpuGetKeyStatus`, `SpuSetKeyOnWithAttr`, written from the game's use; no game TU includes it, the game declares `SpuSetKeyOnWithAttr` locally). All 24 calls the boot, title and stage rungs make without an HLE are covered: the boot rung's calls without an HLE went from 17 to 0 (title and menu 37 to 15, stage 42 to 18; the 15 left are the libgte matrix calls, a later task). D9 S9 now copies VAB bodies into software SPU RAM and returns their sample addresses; S10 sequences the scores; S8 (`libspu1`) drives the software SPU from `libspu.c` and the volume calls through `src/pc/spu/spu.h` only (voice attributes, keys, the key status, the main and CD volumes; the reverb settings stored for S14). Bank state is native and holds no pointer (C8).

**The probe.** `tools/pc/redux_libsnd.py` + `redux/libsnd_probe.lua` (`docs/emulator.md`, "libsnd probe") run the original library in PCSX-Redux under the boot smoke (title, New Game menu, first stage, 450 live frames): every call to the 24 functions with `a0..a3`, the caller (game or library code), `v0`; at each `SsVabOpenHeadSticky` the header's size and count fields as numbers (never bytes), the bytes the call changed in the head in place (offset ranges), and every later load from the head by game code or library code (offsets, widths, counts). One run: 5,576 calls, 7 bank opens, no probe error. **Game-code calls per smoke state** (the library's own 2,598 `SpuSetKey` calls are left out; the PC build has no library code):

| state | calls by the game |
|---|---|
| boot (the logo state, up to the title overlay) | `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SpuSetEnv`, `SsStart`, `SsSetReservedVoice`, `SsUtSetReverbType`, `SsUtReverbOn`, `func_80070974` once each; `SsSetSerialVol` 142, `SsSetMVol` 141, `SsSetStereo` 141; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236 |
| title | none |
| menu | `SsSetSerialVol` 155, `SsSetMVol` 256, `SsSetStereo` 256; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236, `SsVabClose` 2; `SsUtKeyOffV` 2, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| stage (the load) | `SsSetMVol` 26, `SsSetStereo` 26, `SsUtSetReverbType` 1, `SsUtReverbOn` 1, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| live (450 frames) | `SsSetSerialVol` 89, `SsSetMVol` 219, `SsSetStereo` 219; `SsVabOpenHeadSticky` 3, `SsVabTransBodyPartly` 162, `SsVabTransCompleted` 162, `SsVabClose` 1; `SsUtKeyOffV` 2, `SsSetRVol` 1, `SsUtSetReverbDepth` 1 |

Two corrections to the study: `SsSetReservedVoice` is called **once** (`0xF`, returns 15) and the game ignores the result (a statement in `Sound_mixer_step`; the study had it compared, and "later calls return 1" was not reproduced); and the 900 `SpuSetKey` calls per 450 live frames are the library's own (it calls the SPU library itself), not the game's `Sound_key_off_voices_15_to_23`, which made no call in these phases.

**Contract table.** Source: [M] recorded in Redux by the probe, [R] the game's own call site, [P] the public VAB layout, [A] an assumption. A call is recorded (count and scalar arguments) and answered; `tools/pc/libsnd_check.py` (`make pc-libsnd`) replays the recorded calls through the stubs and compares each return with Redux's.

| call | current behavior | source | assumption and what retires it |
|---|---|---|---|
| `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SpuSetEnv`, `SsStart`, `SsSetStereo`, `SsUtSetReverbDepth` | void, record, nothing happens (`SpuSetEnv`: [R] its record's one field is no register the software SPU has) | [R] statements in `Sound_init`, `Sound_mixer_step`; [M] the original's `v0` after them was a leftover register (60, 5, a stack address, 0, 1), not a result | none: no result exists; retired by the SPU model (D9, real sound) only as far as the effect |
| `SsSetMVol(l, r)` | the SPU's main volume, direct mode: `(level * 81h) & 7FFFh` per side (= `level * 3FFFh / 7Fh`, no clamp; 40h -> register 2040h, level 16512 after the register's x2) | [R] `Sound_mixer_step`; [P] psx-spx Main Volume (bit 15 clear = direct, level = register x 2); [M] S19, R2 `r2_vol` (0..7Fh, 80h -> 4080h, FFh -> 7Fh, -1 -> 7F7Fh) | none ([A] before S19: `(level * 7FFFh / 7Fh) >> 1`, clamped) |
| `SsSetSerialVol(s, l, r)` | `s` 0: the SPU's CD input volume `min(level, 7Fh) * 102h` (= `* 7FFEh / 7Fh`: 7Fh -> 7FFEh; none below 0: -1 -> FEFEh), through `pc_spu_cd_input` with no frames (the audio sink reads it back with `pc_spu_cd_volume`); other `s` recorded only | [R] `Sound_init` `(0, 0x7F, 0x7F)`, the game's fades; [P] psx-spx CD Audio Input Volume (signed 16-bit); [M] S19, R2 `r2_vol`; [M] `s` 1 writes the external input volume with the same law (40h/7Fh -> 4080h/7FFEh) | serial 1 (external) has nothing on it, so native records it only |
| `SsUtSetReverbType`, `SsUtReverbOn`, `SsSetRVol` | the SPU's reverb settings (`pc_spu_reverb_set`: type, the master enable, the output volume `level * 7FFFh / 7Fh` in 16 bits, no clamp (80h -> 8101h, 7FFFh -> 0, -1 -> FEFEh); since S14 a voice's EON bit comes from the keyed tone's mode byte, `docs/sound-d9-reverb.md`) | [R] `Sound_mixer_step`, the stage start; [P] psx-spx EVOLL/EVOLR; [M] the scale, S19 R2 `r2_vol` | [A] `SsUtReverbOn` marks every voice (EON); S14. `SsUtSetReverbDepth` writes the same pair with the same scale [M] (R1, R2): S20's (`docs/sound-d9-reverb.md`, "S19 and S20") |
| `func_80070974(0)` | void, record, no effect | [R] statement in `Sound_mixer_step` before `SsSetReservedVoice`; name kept (the library's own reset of the voice table, named by its address) | [A] nothing in game code reads the tables it writes ([R] no reference to them); the SPU model |
| `SpuSetKey(on_off, mask)` | 1 keys the voices on, 0 off, written at once (`pc_snd_spu_write_keys`), the key shadow follows; other `on_off` ignored; libsnd's queued `SsUtKeyOnV`/`SsUtKeyOffV` requests stay queued | [R] one caller, `Sound_key_off_voices_15_to_23` (asm): `(0, 0xFF8000)`; [M] no game call in the recorded runs (the library's own 2,598 calls); [P] psx-spx KON/KOFF; [M] S19, R2 `r2_ks` (`SpuSetKey(2, m)`: no key write, the status unchanged) and `r2_pair` (a queued on or off of the voice is still written at the next tick) | none |
| `SsSetReservedVoice(n)` | records `n`, returns `n` | [M] `(15)` returned 15, the only call; [R] ignored | [A] any other argument: the original probably refuses a count above the 24 voices (`-1`); no game call passes more than 15. A probe with other arguments |
| `SsUtSetReverbType(t)` | returns `t` | [M] `(0)` returned 0 at boot, `(2)` returned 2 at the first stage; [R] ignored | [A] an unknown type probably returns `-1` |
| `SsUtKeyOffV(v)` | returns 0; queues voice `v`'s key off, written at the start of the next `pc_snd_seq_tick`, where the key shadow follows; ends a sequence's ownership of the voice (its release tail then frees it for the allocator), and cancels a key on of `v` queued in the same tick (S11) | [M] 0 on all 4 calls; [M] the SPU write ~0.016 s later (`docs/sound-d9-study.md`); [M] S19, R2 `r2_ks`: the status stays 1 in the frame of the call, 2 after the write; `r2_pair`: an on then an off in one frame write no key on; [R] `Sound_key_off_voice` returns nothing | [A] `v` outside 0..23 does nothing |
| `SsUtKeyOnV(v, vab, prog, tone, note, fine, voll, volr)` | stores voice `v`'s registers from the bank's tone (sample address, ADSR, pitch by rule P, a linear gain `16383 * vol/127 * tone/127 * program/127 * bank/127`) and queues them and the key on to the next `pc_snd_seq_tick` (cancelling a queued `SsUtKeyOffV` of `v`; a second call in the frame replaces the registers); the voice leaves any sequence, and the allocator passes over it while a free voice is left and may take it after that (rule A); returns `v`, or -1 for a voice outside 0..23 or an unknown bank, program, tone or sample | [R] no game caller (Psy-Q API completeness, D9 S11); [P] psx-spx voice registers; [M] S19, R2 `r2_ks`/`r2_pair` (the registers and the key at the tick; the gain 1625 and 7313 at tone 16/72, bank 100; the pitch) and `r2_hold` (no hold: the 15th note of a tick took the voice) | [A] the -1 cases; the call's `fine` added to the tone's |
| `SsVabOpenHeadSticky(addr, id, sb_addr)` | returns `id`, retains the SPU byte base and a copy of all 256 lengths; no head pointer retained or head rewrite | [M/P] D9 study, bank layout; [M] accepted opens return their ID | [A] `-1` for malformed/inconsistent heads, invalid IDs, or body span rounded up to 64 bytes outside 512 KiB; failed opens preserve the old slot; a valid reopen replaces it and resets progress. Head outside `ps1ram` aborts as before. Failure/reopen probes would retire these choices |
| `SsVabTransBodyPartly(buf, size, id)` | synchronous copy to base + logical offset; final span rounded up to 64 bytes from the supplied buffer; `-2` while incomplete, then `id` | [M] 634 calls, 627 incomplete returns; D9 study's 1,120-byte final logical part wrote 1,152 bytes | [A] other sizes copy their logical span, rounding only the final part; a final caller size smaller than that rounded span returns `-1` and leaves the bank incomplete until a sufficiently padded buffer is supplied. Non-64-byte intermediate parts can also leave insufficient SPU tail room. Open reserves the total body span rounded to 64 bytes, so 64-byte-aligned parts with sufficient final source padding can finish; empty body completes once. Invalid ID/size, completed bank, insufficient source span or SPU room return `-1` without changing RAM/progress. Other-size/failure probes would retire these choices |
| `SsVabTransCompleted(m)` | returns 1 | [M] 1 on all 634 calls; [R] ignored; native copies finish before returning | none |
| `SsVabClose(id)` | releases bank state and leaves SPU RAM intact | [M] three closes preserved their RAM spans; [R] void | [A] closing an unknown or closed bank is ignored |
| `SpuSetKeyOnWithAttr(&attr)` | records the voice and field masks; for each voice of the mask writes the fields the mask names as raw registers (`pc_spu_voice_set`: volumes, pitch, start address, ADSR1/2), then keys the voices on together; the shadow follows | [R] `Sound_voice_start` fills the record, mask 0x60093; [M] the first word is the voice mask; [P] psx-spx voice registers | [A] the bit of each field (`include/psyq/libspu.h`), one volume or ADSR word alone keeps the other's last value, a refused address still keys on, a queued `SsUtKeyOffV` of the voice is dropped (R2 `r2_pair` measured `SpuSetKey(1)` instead, which leaves the queued off: evidence against this; no fixture called this one) |
| `SpuGetKeyStatus(mask)` | the mask's lowest voice, from its written key (the shadow) and its ENVX: 1 keyed on with ENVX above 0, 3 keyed on with ENVX 0, 2 keyed off with ENVX above 0, 0 keyed off with ENVX 0; empty mask -1 | [M] S19, R2 `r2_ks` (17 reads beside the voice's ENVX: 3 at the frame of a key on, 1 after, 2 through the release, 0 at its end; masks 3h -> 3, 6h -> 2, 5h -> 3, 0 -> -1); the plain smoke: 0 three times, 1 once; the scripted recording (below): 1 on 83 of 88 calls, 0 on 4, 3 on 1 (its "ENVX 0 at all 88" came from a register file without the live envelope); [R] `func_8001A834` compares with 1 | [A] bits past voice 23 (an empty mask: -1) |
| `SsUtGetVagAddr(vab, vag)` | `base + 8 * sum(lengths[0 .. vag-1])`; argument is the VAG number from tone +0x16 | [M] all 92 results in the D9 study follow this formula; [R] the caller passes it to `SpuSetKeyOnWithAttr` | [A] invalid bank, zero/negative VAG or VAG above the declared count returns `-1`, outside valid SPU byte addresses; failure values remain unmeasured. The old zero-return acknowledgement is removed |

**The VAB layout and the transfer count** (public format [P], every number confirmed by the 7 opens; sizes and counts only). The head: a 32-byte header (form word `pBAV` at 0, file size at 0x0C, programs `ps` at 0x12, tones at 0x14, VAGs at 0x16), 128 program records of 16 bytes (to 0x820), 16 tone records of 32 bytes for each program (`0x200 * ps`), then 256 halfwords, the size of each VAG in units of 8 bytes; the head ends after that table: `hsize = 0xA20 + 0x200 * ps`. The body (the VAGs) is `file size - hsize`, and on all 7 banks it equals 8 times the sum of the table. The recorded banks (ps 3 to 7, 10 to 35 VAGs, bodies of 59,296 to 337,104 bytes) took 71 (id 0), 165 (id 3), 36 (id 2), 29 (id 3 again) and 97 (id 4) calls (banks 0 and 3 are opened twice, at boot and in the menu: 7 opens in all), each ceil(body / 0x800): 234 `-2` returns plus the final `id` in the 236 calls of the boot's or the menu's two loads. The HLE copies the table when opened (entry zero is zero, declared samples are 1..`vs`), sums its lengths, and counts logical bytes down per transfer. [A] nonzero entries outside that range and a sum inconsistent with the stated file size are rejected. Each header read fits both its stated size and `ps1ram`; the logical body must fit at the requested SPU byte base. The game copies the next 0x800 bytes into its staging buffer between the calls, so an immediate `id` would change what the RAM comparison sees; this does not.

**S9 bank storage.** SPU RAM is a separate 512 KiB address space, never a host pointer or a `ps1ram` offset. The copied table survives overlapping VH staging slots. Transfers consume the supplied ring bytes before returning, including final DMA padding; later ring reuse cannot alter SPU RAM. The 72,800-byte bank takes 36 parts: the final 1,120 logical bytes copy 1,152 supplied bytes. Close changes only bank state. [A] no allocator or overlap rejection is added: caller bases determine placement, and overlapping successful transfers overwrite their destination bytes.

The public layout source is [psx-spx VAB/VH/VB](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-file-audio-sample-sets-vab-and-vhvb-sony); the separate address space is [psx-spx SPU](https://psx-spx.consoledev.net/soundprocessingunitspu/). The game's stored `ps` layout, 64-byte final span and address formula are measured facts in `docs/sound-d9-study.md`, not inferred library code. S10 can build sequencing on these bank IDs and sample lengths; S11 can use the SPU byte addresses and already copied ADPCM data when programming voices. Tone parsing, voice allocation, SEQ/SEP playback and libspu attributes are still separate work.

**Decision 3, the head rewrite.** The original `SsVabOpenHeadSticky` rewrites the head in place: 534 to 584 bytes per bank, all between offsets 0x28 and 0x81B (in the 128 program records, up to bytes 8 to 15 of each 16-byte record). The probe's head-read measurement (a Read breakpoint on the head from the open to the `SsVabClose`, each load classified by the pc: library text or game): **the game's own loads of a head are 7 per sound start, 1 to 4 bytes wide, all inside one tone record** (the tone records start at 0x820 and are 32 bytes each; the loads are at bytes 2 to 0x17 of the record: 0x862-0x877, 0xCE2-0xCF7 and 0xC22-0xC37 for the records the menu and the first stage's load start) in the menu and the stage's load, and **none at all in the live frames**; the title has none. The rewritten range is below every one of them. The library's own loads (offsets 0 to 7 and the program records) are not run on the PC. **Recommendation: (a) is enough for the title, the menu and the first stage; (b) is not needed.** Two consequences for the RAM comparison (`make pc-ramhash`): the heads sit at `VAB_AREA + id * 0x1820` (0x8014B000 to 0x801528A0, five slots), and after an open the 534-584 bytes of each head differ between the PC and Redux; those pages need an exclusion (H.2 class `sound-staging` in `config/pc_ram_excluded.yaml`) unless (b) is built; I did not add one (not in the task, and the PC does not reach the opens yet). (b) becomes necessary only if a later game path reads program records (function `Sound_voice_start` reads tone records through a pointer, [R]; the SUPPORT overlay and other stages are not measured).

**`SpuGetKeyStatus`, the key shadow (built in D9 S8, `libspu1`).** The one nonzero return (1) of the plain smoke came in the first stage's load, for a voice the menu keyed on and nothing keyed off (`SpuSetKeyOnWithAttr`'s voice mask 0x20000 two phases earlier). The game only lets a lower-priority command lose when the voice is keyed on. `libspu.c` keeps a 24-bit shadow, set by `SpuSetKeyOnWithAttr`'s voice mask and `SpuSetKey(1, mask)`, cleared by `SpuSetKey(0, mask)` and `SsUtKeyOffV`; it reproduces all four plain values, and `pc_sndtest` checks it directly. The replay cannot feed it: the recordings hold the record's address, not its fields, and the library's own key writes are not replayed, so every replayed status is 0 (acknowledged below; the real-sound replay, S12, would let it reproduce the 1s). The contract check lists the `SpuGetKeyStatus` differences in `config/pc_libsnd_acknowledged.yaml` with their reasons; a count that changes is a failure. Sample addresses now require exact comparison.

**The sequence player (task m7-sndsep).** The plain smoke never reaches it. `redux_libsnd.py --press cd:9+400 START --press cd:9+700 CROSS --until-pass 7700`
(scripted input through the chained `redux/frame_probe.lua`; the run fails unless the frame log shows every press at its moment, released, and the endpoint at
that pass) writes `build/pc/libsnd/libsnd-sep.json`, which `make pc-libsnd` replays beside the plain recording (34 watched functions). [M] In the live first
stage: `SsSetTableSize(_, 4, 4)`; one `SsSepOpen(0x8013B000, 4, 2)` returned 0; one `SsSepPlay(0, 0, 1, 1)`; `SsIsEos(0, 0)` returned 1 299 times (once a
frame); `func_80070694(0, 0, 0x64, 0x64)` 299 times (`v0` ignored). The user path (START three times) gives the same calls with `SsIsEos` 4,516 times;
neither run closes or stops a sequence. The game keeps the access number in its slot (-1 = none) and stores `SsIsEos`'s result each frame in the slot's
"played" byte, which `Sound_command_start_sep` reads to tell a repeated command from a new one. m7-mainbig4 converts `Sound_command_start_sequence`, the SEQ command twin, to FUNCTIONAL and adds native `SsSeqOpen`/`SsSeqPlay`. [R] Its open return is a slot halfword; -1 skips play, fade reset and command-id update. The caller passes play mode 1 and repeats 0 for a nonzero whole command byte 1, otherwise 1. The S10 native sequencer now parses the scores and advances them through `pc_snd_seq_tick()`; the caller fixture supplies synthetic empty scores so it continues to test the caller independently of score timing.

**D9 S10 sequencing.** `src/pc/psyq/libsnd_seq.c` reads the public SEQ/SEP formats with checked byte/VLQ readers, validates the complete linear event stream before allocating an access, and checks live RAM again while playing. SEQ ends at EOT within PS1 RAM; SEP records have their own checked lengths and sequential ids. The native sized entry additionally bounds both formats by the supplied length. It handles channel and meta running status, velocity-zero note-off, program changes, CC7/10 (and expression CC11), pitch bend, FF51 tempo changes, FF2F EOT and CC99/CC6 phrase loops. Other length-delimited meta and channel-pressure events are consumed without an effect; unsupported system events fail closed. [P] Sources: [psx-spx SEQ/SEP and VAB layouts](https://psx-spx.consoledev.net/cdromfileformats/), [loveemu's original SEQ format notes](https://loveemu.hatenablog.com/entry/20060630/PSX_SEQ_Format), and [psx-spx SPU pitch](https://psx-spx.consoledev.net/soundprocessingunitspu/). No library assembly or third-party implementation was read.

The S9 bank open copies public program/tone metadata before the game's staging head can be reused. Notes select every tone whose key range contains the key, resolve its one-based VAG through `SsUtGetVagAddr`, and program the SPU sample address, ADSR, pitch and stereo gain before key-on. Active controllers and bend update registers without rekeying. Note-off, stop, pause, close and EOT key off owned voices. These are voice events, not a claim of rendered-audio agreement (ADSR/mixing and S12 acceptance are separate tasks).

| call | current HLE | evidence and remaining measurement |
|---|---|---|
| `SsSeqOpen(addr, vab)`, `SsSepOpen(addr, vab, n)` | validate header, resolution, nonzero tempo, meter and stream; return lowest free access below s_max, or -1 without allocation; bank must be 0..15; SEP count must be 1..t_max | [M] first SEP access 0; [P] formats; [A] allocator, invalid-input policy and opening before the bank is resident; S2 will measure |
| `SsSeqPlay`, `SsSepPlay` | mode 1 starts a sequence; pause/resume is **unresolved** (S2's `b_pause` mode-0 call at t=8 did not stop the key-ons: `docs/sound-d9-study.md`), so no mode-0 or resume mapping is modelled; others ignored; repeats 1/2 mean one/two total plays, 0 infinite, negative treated as 1 | [M] recorded SEP `(0,0,1,1)`; [A] repeat/control details; S2 will measure |
| `SsSepClose`, `SsSeqClose` | key off the access's voices and free the shared access number; unknown ignored | [R] callers; [A] shared table/close details; S2 will measure |
| `func_80070114(acc)`, `_SsSndPlay_8007013c(acc, seq)` | stop all / one sequence and key off its voices; the next play restarts from the beginning | [R] callers; [A] stop semantics; S2 will measure |
| `SsIsEos(acc, seq)` | 1 only while playing; 0 before play, while paused, after stop, EOT or close, and for invalid ids | [M] 1 during recorded playback; [A] transitions; S2 will measure |
| `func_80070634`, `func_80070694` | clamp sequence left/right gains to 0..127 and update active voices | [M] recorded SEP gain arguments; [A] gain law and clamping; S2 will measure |
| `SsSetMono` | records the call only | [R] caller; [M] S19, R2 `r2_mono`: no SPU register store and no change to any voice volume, new notes pan as in stereo, a held note untouched | none |

**Integration and assumptions.** S6 calls `pc_snd_seq_tick()` once per nominal 60 Hz sound tick, after the game's vsync callback; this module has no SDL/wall-clock dependency and does not edit the clock. The accumulator uses integer resolution-microseconds and carries unused tick time through tempo changes. [A] events at zero delta begin on the first hook; **the recording wins over the old reading of the log** (D9 S18, recording R1, `docs/sound-d9-alloc.md`, "Rule T"): the one-hook lag of every recorded key on is not a later first event but the library's key write. Redux's tick `SsSeqCalledTbyT` writes the key masks (and EON) its previous tick collected before it walks the scores [M], so native now does the same (`seq_key_flush`): a tick's note keys reach the SPU at the next tick's start. The scripted capture: 81 of 81 score key ons on the recorded voice, 79 on Redux's tick, 2 (the stage score's first note, 25.000 nominal hooks after the play) one tick early [?]; its 161 ticks with differing masks fall to 38, listed in `config/pc_libsnd_acknowledged.yaml` (`bank: libsnd-sep: tick`, exact count and digest, so any other change fails `make pc-libsnd`); the game-over replay pairs 1,271 of its 1,273 key ons on Redux's tick. The first-hook [A] itself stays: R1 keys the jingle's first note (8.57 hooks) on at the 10th tick after `SsSepPlay`, consistent with it; a first event at delta 0 is not isolated by these figures); each track restarts its channels and tempo on a whole-score repeat; pause preserves its cursor/time but keys off held notes, which are not retriggered on resume. CC99 20/30 and CC6 implement one phrase loop, with count N meaning N extra traversals and 127 infinite; nested loops are unsupported. An event budget yields malformed zero-time infinite loops to the next hook. S2 will measure repeat 0/1/2, pause/stop/close, first-event phase, phrase counts and suppression across vblank. S6 must resolve skipped/coalesced ticks from that measurement; this hook assumes each call is one tick.

Tuning: rules P and R [M] (`docs/sound-d9-alloc.md`); [A] the tone's separate down/up bend ranges. Gain multiplies velocity, CC7/11, tone/program/bank and sequence gains linearly; pans add around 64 and attenuate the opposite side linearly. S2 will measure bend rounding/endpoints, default controllers and gain/pan laws. These choices are contained in the sequencer and pinned by synthetic register vectors. **S11 allocator** (`libsnd_seq.c`, the comment above `pick`). Each matching tone of a note takes its own voice while another candidate exists (with none, rule 3 can take the note's own earlier tone [?]) in `[0, reserved_voices)`, clamped to 24 (with the game's `SsSetReservedVoice(15)`, voices 0..14; 15..23 stay the game's direct effects). A voice is busy while `SsUtKeyOnV` holds it or a key on/off is still queued for it (`pc_snd_spu_pending`); busy voices are never taken. The lowest free voice (not sounding, not busy, envelope off or released to 0), else a stealing pass over the other voices, then over the same-tick voices, else the tone is dropped: rule A [M] in `docs/sound-d9-alloc.md`. Of the scripted SE capture's 81 key ons below voice 15, 28 land on the lowest voice not keyed and a fixed 6-tick release-tail model matches 52, so the tail is consistent with the capture but its length comes from the envelope model, not a measurement. The game-over capture (`snd-gameover1`) is the first with a full reservation (the jingle over the stage music): its rule figures are in "Game-over jingle (D9 S13)" below.


Before S9, `make pc-libsnd` over both recordings replayed 26,912 game calls: 3,048 returns compared, 2,871 equal, 177 acknowledged (`SpuGetKeyStatus` 85, `SsUtGetVagAddr` 92). S9 removes the 92 sample-address allowances. Those recordings are absent in the S9 workspace, so these counts are historical, not a new replay result. The `SpuGetKeyStatus` difference is now a replay limit, not a game one: since S8 the live game feeds the key shadow, which answers 1 for a keyed-on voice
as the original did; the replay keys no voice (above), so its 85 statuses stay acknowledged.

**Tests.**
- `pc_sndtest` (`src/pc/sndtest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3): every stub's return and recorded arguments on hand-derived cases; `SsVabTransBodyPartly`'s count on synthetic heads built from the layout above: a body of exactly 0x800 (1 call), 0x808 (2), 0x7F8 (1), 0x1000 (2), three VAGs adding up to 0x808 (2), the smallest (8 bytes: 1), no VAG at all (1), and two bodies that mimic the game's own sizes (71 and 165 calls); two ids interleaved (the counts and the `-2`s are per bank, the bank that finishes first is not disturbed by the other); other sizes (0x1000 twice, size 0 and negative refused); the reject cases (id out of range, wrong form word, 0 and 129 programs, 256 VAGs, a file one byte below its head, a failed open leaving an open bank alone); the head untouched by open, transfer and close (Decision 3 (a)); the reserved-voice rule; the names table; a head outside `ps1ram` aborts with a message. S9 adds a three-program bank with independent sample intervals, byte-for-byte SPU contents and final-tail guards, ring reuse and copied-table retention, first/middle/last and invalid VAGs, close/reopen, all source/SPU/header bounds, and the seven measured bank body sizes (634 submissions, 627 incomplete returns). S10 adds synthetic multi-sequence timing, tone/pitch/controller, repeat/control/EOS and parser-bound vectors in `seqtest.c`; the timing reference independently integrates score deltas into seconds and rounds to sound ticks. S11 adds allocation cases in `seqtest.c`: the lowest free voice, the reservation boundary (no voice at or above 15), a release tail kept until envelope 0, sixteen notes on fifteen voices (the steal and its age order), the priority gate, the releasing voice of the lowest envelope, a queued `SsUtKeyOffV` then `SsUtKeyOnV` in one tick (and the reverse), and a one-voice reservation held by `SsUtKeyOnV` (the sequencer's note is dropped). The suite reports one line `pc-sndtest: PASS (N checks)`. `pc_sndtest --replay IN OUT` is the C side of the contract check. S12 adds synthetic replay cases (`test_replay_synthetic`: a one-program VAB and a one-note SEP built in a temp directory, no game data): the `ret` lines keep the input's call order and numbers; a `tick` line whose expected masks differ from native is traced as `mismatch` and counted; an `eos TICK ACC SEQ` expectation one tick off the native EOS is a `mismatch` and counted, the exact one is not.
- `make pc-libsnd` (`tools/pc/libsnd_check.py`; needs the probe's `build/pc/libsnd/libsnd.json`, so `make redux` and one run of `tools/pc/redux_libsnd.py`; not part of `make`, `make check` or `make pc-test`): writes the game-code calls of the recording as `replay.in` with, before each open, a synthetic head built from the probe's numbers (programs, VAGs, the table's sum, the file size) at the recorded address in a scratch `ps1ram`. For recordings containing `SsUtGetVagAddr`, the individual lengths come from matching local extracted VH metadata (programs, VAG count, file size and table sum); missing or ambiguous matches are setup errors. Only numeric `vag INDEX SIZE8` directives enter the replay file; no sample bytes or addresses inferred from recorded returns. The API-only replay also supplies explicitly synthetic empty SEQ/SEP records at sequence opens and does not advance the sound clock; it does not validate score events or EOS timing (S12's bank replay below does: `--bank DIR --trace FILE` adds `load ADDR FILE OFF SIZE` (bytes from a local file into the scratch `ps1ram`), `tick N OFF ON` (one sequencer tick with the recorded key masks; a differing native mask is traced `mismatch`) and `eos TICK ACC SEQ` (the tick the original's `SsIsEos` first saw the end; traced `want eos ... native T|none`, `mismatch` unless equal); `attr MASK ADDR PITCH ADSR1 ADSR2 VL VR [START [WANTPITCH]]` (a key event's recorded voice registers, addresses normalized to the bank; ADDR the requested SE address, START the start register and WANTPITCH the pitch register the recording saw, which the native ones must equal; the capture has no copy of the game's record, so the checker passes the recorded pitch as both PITCH and WANTPITCH); the trace ends with one `summary` line of the counts; `libsnd_check.py` judges the trace: unlisted `tick`/`se`/`voice`/`eos` differences fail, the yaml's `bank:` entries (exact count, identity digest, reason) are `ACK`, `--bank-diagnostic` only reports). It runs `pc_sndtest --replay`, and compares every return in the width of the stub's C type; the stubs that return nothing are listed as "return ignored". The original pre-S9 plain run had 2,978 game calls, 1,290 returns compared, 1,285 equal, 5 acknowledged; the exit is 0 (equal or acknowledged), 1 (`call #N name: ours X Redux Y`) or 2 (setup). An acknowledgement (`config/pc_libsnd_acknowledged.yaml`) names the count, the one value the stub may return and the reference values it may differ from (`SpuGetKeyStatus`: stub 0, Redux 1 or 3): a changed stub return with the same count is a DIFF. The probe (`redux_libsnd.py`) fails a log in which any call has no recorded return and refuses an existing output that has another hard link. Output only under `build/pc/libsnd/` (the `pc-cd` path rules). Tests: `tests/test_libsnd_check.py` (includes the whole check on a synthetic recording through the real stubs when `pc_sndtest` is built, and the bank judge on a synthetic VAB/SEP: a dropped key off and an EOS one tick off fail the command, an exact `bank:` entry is `ACK`, a wrong digest fails, a stale entry is a note, address-only and pitch-only voice differences and an SE start address are reported by kind, and SE keys replayed through `pc_sndtest`: an equal control passes, a programmed start other than the requested address's and a pitch-only difference fail the command with an `se` DIFF) and `tests/test_redux_libsnd.py` (the probe's parser, validation, analysis and runner with Redux mocked, static checks of the Lua file).

**`make pc-game` after this task.** The game's `main` now runs `__main`, the sound set-up (`Sound_init`: `SsInit`, `SsSetTableSize(4, 4)`, `SsSetTickMode(1)`, `SsSetSerialAttr(0, 0, 1)`, `SsSetSerialVol(0, 127, 127)`, `SpuSetEnv`, `SsStart`: each recorded once with the arguments Redux saw) and enters its frame loop, where it spins on `Frame_vsync_count[0] < lim` (`src/main/game.c`, `Game_run_frame_loop`): `pc-game: FAIL (no exit within 20 s: hang)`. That is the vblank (the clock's vblank callback is not driven by a game thread yet): the idle hook, M7 task 12. No `pc_missing_*` stop remains before it.

### Game-over jingle (D9 S13)

D9 step S13 (`docs/sound-d9-plan.md`; tasks `snd-gameover1`, `sndgover1-r2`). On the play path that dies (the presses
below; no START), main state 9 (`Game_over_state`) plays `m_gover.sep` at step 2 and leaves step 4 when `SsIsEos` reports the
end; `pc_game` now plays it through the HLE and the software SPU. `--trace-state` also prints `pc_game: main state S/T at
pass=.. vblank=..` on each state-9 step and `pc_game: seq 0/0 playing|ended at ...` for access 0, sequence 0.

**The sound clock needs a sink.** Without a WAV or a device the sequencer never ticks (S6), so `SsIsEos` never turns. Since
m7-pcplay2, `--no-audio` without `--audio-wav` installs a null sink (`pc_audio_open_null`, `src/pc/sdl/audio.h`): it renders the
frames due and discards them, and the sequencer ticks at the same points, so a headless death reaches GAME OVER and the title
(`config/pc_play_death.press`: the same state trace and Jev state log as the `--audio-wav` run). A headless run with neither
flag still has no sink.

**Timing** (one local and one farm run, headless with `--audio-wav`; two Redux captures with
`tools/pc/redux_libsnd.py`, byte-identical). The jingle starts at `SsSepOpen(0x8013B000, 4, 1)` on both sides
(in `pc_game` with `SsSepPlay`, in the pass that enters step 3: `seq 0/0 playing` 0 → 1). Step 4, the wait for the end,
begins 38 vblanks later, so its 402 vblanks are part of the 440-vblank playback:

| | Redux | `pc_game` |
|---|---|---|
| jingle start (`SsSepOpen`) | frame 14,889 | pass 6,767 (enters step 3), vblank 13,679 |
| step 4 (the `SsIsEos` wait) begins | | pass 6,786, vblank 13,717 (+38) |
| EOS / step 4 → 5 | frame 15,329 (start +440) | pass 6,987, vblank 14,119 (start +440; step 4 lasts 402) |
| `SsIsEos` first 0 → 1 poll gap | 86 | 84 |
| leaving GAME OVER (step 6) | | pass 7,019, vblank 14,183 |

The measured offset is 14,889 − 13,679 = 1,210 vblanks. The two known parts give 1,211: the BIOS boot against
the HLE boot (+1,512) minus LIVE pacing (−301). The 1 frame is within the stamps' uncertainty (Redux
stamps a call when its probe sees it, `pc_game` at its vblank).
`SsIsEos` is polled at another phase on each side (the table's poll gaps), so each EOS frame is known only within its
poll; only the interval is compared (440, 440). The farm run (farm-built `pc_game`, gcc 13.3, `MML_PC_MISSING=abort`):
the same passes and vblanks for steps 3 to 6, no missing function.

**Acceptance commands** (local, on the real captures; neither can succeed on a missing capture or an empty comparison, `docs/commands.md`). LOG is the stderr of `pc_game --trace-sound --trace-state --audio-wav FILE ...`:

```
.venv/bin/python tools/pc/libsnd_check.py --json build/pc/libsnd-gover.json --acknowledged config/pc_libsnd_gover_acknowledged.yaml --bank-diagnostic --require-evidence
.venv/bin/python tools/pc/libsnd_live.py LOG build/pc/libsnd-gover.json --require-evidence
```

They prove that the comparison really ran (returns, bank replay, key ons, voice records, EOS on both sides); the differences themselves stay in the figures below, and the bank replay's stay diagnostic (`INFO`).

**Live comparison** (`pc_game --trace-sound` against the capture, `tools/pc/libsnd_live.py`, local only; frame 0
is each side's `SsSepOpen`, window −420..+520): 6 of 15 key-on groups took other voices before the m7-sndalloc2-r1 rules, **1 (group 9, [?])**
after, with r2's same-tick rule too (`docs/sound-d9-alloc.md`, "Results" and "Group 9"; live 7, 11, 14). The figures below and the table's live column are the run before.

- **Calls:** Redux 2,155, live 2,148, equal per function except three SE ones (last at −92):
  `SpuGetKeyStatus` 20/21, `SpuSetKeyOnWithAttr` 20/16, `SsUtGetVagAddr` 20/16. **Order:** 2,099
  equal in (frame, function); the rest are 35 SE runs (−408..−96) and 4 transfer-pacing runs (L: live one call behind Redux through each of the two transfers, four endpoint count differences, inaudible: `docs/sound-d9-alloc.md`, "Bank-transfer pacing"; the
  `SsVabTransBodyPartly`/`SsVabTransCompleted` pairs, Redux −64/−38, live −40/−6). **Arguments:** 2,094 of the
  2,099 equal after normalisation (813 in all four raw slots, 1,281 only after ignoring pointers and slots past
  the arity); the 5 others are SE (−396, −388 ×2, −364, −92).
- **Key events, ticks 0..440:** ticks with a key mask: Redux 19, live 18. Key ons: 38 each, paired in order, 26 on the same
  voice, each live one a frame earlier (T: the stamp).
  Key offs: Redux 15 ticks, the first at +1 with mask 0x7FFF (K: voices 0-14 at the start), live 14, the first at +15 with 0x4.
- **Groups:** 15 each, sample addresses equal as multisets in every group, 27 key ons on a voice of the group's set.
  Tally (before): A ×2, B ×4, P ×4, R ×6.

The replay column is the native allocator with rules A, P, R, K under `pc-sndtest --replay` (corrected banks, below; tick = 13,369 + frame), "=" where it equals Redux:

| group | Redux (frame: voices) | live (frame: voices) | replay | rule |
|---|---|---|---|---|
| 1 | +10: 0, 1, 2 | +9: 0, 1, 2 | = | P (sample 0x6A180: Redux 0x8B1, live 0x843) |
| 2 | +11: 3, 4 | +10: 3, 4 | = | = |
| 3 | +16: 5 | +15: 5 | = | P |
| 4 | +21: 6 | +20: 6 | = | P |
| 5 | +27: 7 | +26: 7 | = | P |
| 6 | +79: 2, 5, 6 | +78: 2, 5, 6 | = | = |
| 7 | +80: 8, 9, 10 | +79: 8, 9, 10 | = | = |
| 8 | +130: 11, 12, 13 | +129: 11, 12, 13 | = | = |
| 9 | +131: 11, 12, 14 | +130: 2, 5, 14 | +130: 7, 11, 14 | A; open [?] (voice 7's sample has ended; `sound-d9-alloc.md`, "Group 9") |
| 10 | +181: 2, 5, 6 | +180: 6, 7, 8 | = | B |
| 11 | +183: 8, 9, 10 | +182: 1, 9, 10 | = | B |
| 12 | +233: 1, 4, 7 | +232: 2, 4, 5 | = | B; R ×3 (Redux 0x16A0, live 0x16A1) |
| 13 | +234: 11, 12, 13 | +233: 11, 12, 13 | = | R ×3 |
| 14 | +284: 5, 6, 9 | +283: 1, 7, 8 | = | B |
| 15 | +286: 5, 10, 14 | +285: 2, 10, 14 | = | A (Redux re-keys 5) |

Rules T, A, B, P, R and K are resolved [M] in `docs/sound-d9-alloc.md` (m7-sndalloc2-r1): T the stamp; A stealing (lowest
envelope, then the older key on, then the lower index, voices keyed in the same tick last); B the cascade A started; P and R
the pitch (the fine tune raises it, floored 1/16-semitone steps); K the end key off (every voice the score keyed). Open there:
tone priority and a second overflow in one tick (17 notes) [?].

**Replay** (separate evidence: `libsnd_check.py` feeds the capture's calls to `pc-sndtest --replay`, so the order is the
capture's; local only): 25,481 calls and 13,951 ticks replayed, 0 unexpected bank differences. SE key
ons 384/384 on the recorded voice and address; score key ons 1,273/1,273, all paired, 824 on the recorded voice (537 before `libsnd_check.py` stopped copying the sector pad into SPU RAM: `sound-d9-alloc.md`, "Results"), native 1 tick
earlier (1,271) or 2 (2). `KNOWN_SCORES` is keyed by address, bank and record count (`m_gover.sep` and `m_op01b.sep` share
0x8013B000, bank 4). The jingle ends in polled ticks (13,807, 13,809], native at 13,808. The plain replay (no ticks) differs
in 73 `SsIsEos` returns (frames 15,329-15,471: no sequencer) and 403 `SpuGetKeyStatus` returns of the known class (ours 0,
Redux 1 or 3; the shared yaml acknowledges only the scripted capture's 85, so this capture has its own list, `config/pc_libsnd_gover_acknowledged.yaml`, with those exact counts). The
jingle window (ticks 13,379-13,655): 38 key ons, 37 on the recorded voice, 14 of 15 groups equal (the replay column; the earlier 15 of 15 relied on the wrong bytes).

**Listening.** The S14 reverb unit was measured against Redux. S20 closed as an acknowledged deviation (R-Q6, 2026-11-29, `docs/sound-d9-reverb.md`). The user listens to it beside the earlier dry render (the same command writing `build/pc/gover-no-reverb.wav`, made before S14):

```
P="--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --press pass:4600 UP,100 \
   --press pass:5100 CROSS,8 --press pass:5250 CROSS,8 --press pass:5320 RIGHT,8 --press pass:5380 CROSS,8 \
   --press pass:5500 UP,80 --press pass:5620 RIGHT,30 --press pass:5700 LEFT,60 --press pass:5800 DOWN,60 \
   --press pass:5900 SQUARE,8 --press pass:5980 R2,30 --press pass:6080 R2+SQUARE,10 --press pass:6200 CROSS,8 \
   --press pass:6300 CIRCLE,8 --press pass:6400 R1,30 --press pass:6480 L1,30 --press pass:6560 L2,30 \
   --press pass:6640 TRIANGLE,8"
.venv/bin/python tools/pc/game_run.py --frames 7600 --timeout 1500 $P --trace-state -- --audio-wav build/pc/gover-reverb.wav
aplay build/pc/gover-reverb.wav       # measured against Redux; S20 closed as an acknowledged deviation (R-Q6, 2026-11-29). The jingle starts near 228.0 s (vblank 13,679)
```

The WAV (about 45 MB) stays in `build/`, never in git.

### The stage score over a long run (D9 S21)

R5 (`config/pc_r5_bgm.press`, the title menu, about 190 s of the first stage's score through three loop rewinds, the pause screen, a
soft reset and the score reopened) is compared by `tools/pc/libsnd_bgm.py` (`make pc-libsnd`'s last step; a SKIP without the local
recording; `docs/commands.md`). `pc_game --trace-sound` prints a CC99 loop rewind as `pc_game: snd rewind vblank=V tick=T acc=A seq=S n=N`
(T the sound tick of the CC99 30 that rewound sequence S of access A for the N-th time since its play; the line comes at that
sequence's next event, V), and `pc_sndtest`'s bank replay as `rewind TICK ACC SEQ N` in its trace. Figures and the attribution of
every difference: `docs/sound-d9-alloc.md`, "R5 and S21" (rewinds on Redux's tick, 97.9 % of the score key ons on Redux's voice,
the stage change and the pause equal).

### Listening list (D9 S23)

**Result (user, 2026-11-10): all four files sound good** (`menu-se.wav`, `stage1-bgm.wav`, and `door-xa.wav` / `gameover-jingle.wav`
as regenerated by m7-q35abs1 after the m7-sndxadrop1 XA fix, `cd_dropped 0`).

**1.0 audio sign-off (R-Q6, user, 2026-11-29).** The user runs this listening check at the release revision.
S20 is closed as an acknowledged deviation against the Redux emulator. The archived emulator comparison
reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands within ±3 dB per channel. The opening
KON gap is 735 samples on native and 747 on Redux (12 samples, 0.27 ms). The fresh Redux
capture reached 149/166, with two additional left-channel misses from changes in its dry and wet components.
The cause of those changes is open. Shifting the second KON reached 164/166. The private r4subtick2 trial replaying all 15 KONs
reached 165/165. Further S20 investigation is optional after 1.0. [S20 measurements](../sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).

Four WAV files for the user to listen to (task `m7-sndlisten1`, 2026-11-10). Each is a headless `pc_game --audio-wav` run: no window,
no sound device, the same bytes on every run (each command below was run twice and gave identical files). Each file starts at
power-on and ends a few seconds after the part worth hearing; the times below are positions in the file (minutes:seconds). `aplay`
plays from the start, so wait for the time given, or open the file in a desktop player that can jump ahead. The files are game output:
they stay in `build/pc/listen/` and are never committed. Run the commands from the repository root after `make pc-game`; each takes
about a minute.

```
mkdir -p build/pc/listen
```

**1. Menu sound effects** (`menu-se.wav`, 2:30.0, 26.5 MB). The title menu of R5's route (`config/pc_r5_bgm.press`), stopped
5 s after New Game. The menu has no music, so only the sound effects play.

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press-file config/pc_r5_bgm.press --frames 4497 -- --audio-wav build/pc/listen/menu-se.wav
aplay build/pc/listen/menu-se.wav
```

Listen from 2:07: START at the title (2:07.4), the cursor moving down (2:10.1, 2:12.1), confirm into the Options screen (2:14.1),
two cursor moves there (2:16.1, 2:17.4), cancel back (2:19.4), the cursor moving up (2:21.4, 2:22.7) and confirm on New Game (2:24.7).
Each should be one short, clean sound, at the right pitch, with no click or cut-off. A soft tick that repeats between the presses
is the game's own (it asks for that sound itself). The script's later presses never go down because the run ends first; the
wrapper says so, and that is expected.

**2. The first stage's music past its loop** (`stage1-bgm.wav`, 3:59.0, 42.2 MB). The same route into the first stage, the player left
standing.

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press-file config/pc_r5_bgm.press --frames 7165 -- --audio-wav build/pc/listen/stage1-bgm.wav
aplay build/pc/listen/stage1-bgm.wav
```

The stage music starts at 2:36.9. At 3:50.9 (74.0 s later) the tune reaches its end and jumps back to its loop point (the rewind
`--trace-sound` prints at vblank 13,856, on Redux's tick: "The stage score over a long run" above). The jump should be seamless: no
gap, no click, no note that hangs on or goes missing. The file ends 8 s after it.

**3. The XA streamed audio into the door scene** (`door-xa.wav`, 3:00.8, 31.9 MB). XA is the audio the game streams from the CD
(the "XA in `pc_game`" route above, stopped 5 s after the door scene).

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press cd:9+400 START --press cd:9+700 START --frames 5420 -- --audio-wav build/pc/listen/door-xa.wav
aplay build/pc/listen/door-xa.wav
```

After New Game (2:17) the streamed audio starts at 2:23.3 (vblank 8,598) and is loud until about 2:50. The door scene (2:53.4 to
2:55.8, vblanks 10,405 to 10,545) is a quiet stretch of it. Listen for a clean start at 2:23, normal pitch and speed, and no
crackle, hiss bursts or dropouts, in the quiet part too. (The streamed audio before the title, from 0:07.6, is the same path.)
S22's original sample-clock R4b comparison and sndxa3 follow-up are in `docs/sound-d9-xa.md`.
The original scene-state start is +0.51 vblank (≈+372 samples native later), ±1 vblank; content-aligned −69 samples
is only a self-consistency check. The follow-up independently timestamps ReadS: command-to-onset start **PASS,
+9.804 samples native later**, against marked **interpreter** Redux, within the 294-sample double-speed sector.
This does not timestamp the original dynarec recording or test scene-to-command scheduling.
The sndxa4 cadence study supersedes the original fixed-anchor level FAIL (604/732): **PASS 732/732** active
100 ms channel-windows within ±1 dB and **42/42** channel-bands within ±3 dB after removing only 97 isolated
silent packet-boundary frames from the original Redux reference and choosing one waveform anchor. CD read
interrupt delivery lateness explains its roughly 59 ppm accumulated content delay; native independent-model
agreement and gains are unchanged. This is an acknowledged reference deviation under the psx-spx-first rule,
not a native sink fix. Drive-path start passes, but scene-to-command scheduling remains untested (±1 vblank)
and full scene-start acceptance unproved. Reverb stays **unverified**.

**4. The game-over jingle with reverb** (`gameover-jingle.wav`, 4:02.3, 42.8 MB). The game-over route of "Game-over jingle
(D9 S13)" above, with S20's reverb registers, stopped about 6 s after the jingle's echo dies away.

```
P="--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --press pass:4600 UP,100 \
   --press pass:5100 CROSS,8 --press pass:5250 CROSS,8 --press pass:5320 RIGHT,8 --press pass:5380 CROSS,8 \
   --press pass:5500 UP,80 --press pass:5620 RIGHT,30 --press pass:5700 LEFT,60 --press pass:5800 DOWN,60 \
   --press pass:5900 SQUARE,8 --press pass:5980 R2,30 --press pass:6080 R2+SQUARE,10 --press pass:6200 CROSS,8 \
   --press pass:6300 CIRCLE,8 --press pass:6400 R1,30 --press pass:6480 L1,30 --press pass:6560 L2,30 \
   --press pass:6640 TRIANGLE,8"
.venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7197 -- --audio-wav build/pc/listen/gameover-jingle.wav
aplay build/pc/listen/gameover-jingle.wav
```

The jingle starts at 3:48.0 (vblank 13,679). Its notes stop at 3:55.3 (vblank 14,119), and the reverb's echo fades out by about
3:56.5. The echo should sound like a room and die away smoothly, with no click, buzz or sudden cut. The reverb is still
**unverified** against Redux: R4a remains FAIL (122/167 judged channel-windows within ±1 dB, both spectra 21/21).
The component experiment (`docs/sound-d9-reverb.md`, "R4a component attribution") uses corrected wet/dry counterfactuals: 35 wet-only, 9 both, 1 dry-only
(234.3 R), no unexplained; 44/45 pass wet replacement, which locates wet-path sensitivity
without proving a reverb-core defect; CD is zero and key offsets stay
within −10 to +32 samples. The dry-only 234.3 R difference is relative KON timing: using the measured per-note
offsets puts the dry sum within 0.1 dB (+0.078835). Attribute the 42-sample spread to Redux batching versus native
scheduling (S18 rule T) before changing it. The wet-input/history replay (`docs/sound-d9-reverb.md`, "R4a wet input and history")
leaves 235.3–235.5 L and four silent-input R tail failures after reference-input substitution; no native defect is established.
Q20's pair (`build/pc/gover-reverb.wav` beside
`build/pc/gover-no-reverb.wav`, "Game-over jingle (D9 S13)") stays the reverb against no-reverb check. Both were made before S15 (no
XA) and before S19/S20, so their jingle differs from this file's in almost every sample: compare within the pair, not across.
Until m7-sndxadrop1 this route's exit line counted `cd_dropped 308096`: from 2:34.6 to 3:24.4 the game plays 18,900 Hz mono XA, and
the SPU's CD queue (4,096 frames then) kept only 4,096 of each sector's 9,408 frames, so that stretch played in bursts with gaps
("XA into the CD queue" above). It now counts 0; the file changed only in that stretch (213,432 frames differ, the jingle and every
other frame are the same), and the other three files are byte-identical to before.


## Boot-rung RAM comparison

The equivalence test of the boot rung (D4', D-M7 in `docs/PLAN.md`; M7 study section H): the PC's 2 MiB of `ps1ram` at fixed moments
of the boot against Redux's at the same moments, page by page, exact inside a mask list. This section is the Redux side and the
comparer; the PC side (`PC_HOOK` in `Cd_request_finish`, `pc_game --ramhash FILE`) comes with the PC entry (M7 task 8). Tags: **[M]**
measured by the committed command. Hashes, addresses and counts only; a RAM dump never leaves Redux.

**Moments.** Checkpoint 0 is the first entry of `main` (`Game_run_frame_loop`, the first game function; the ELF has no symbol `main`) while gp is
ROCK_NEO's (LOGO.EXE has its own gp and code at the same addresses). Checkpoints 1..N are the entries of `Cd_request_finish` (a C function,
`src/main/cd_loader.c`: the CD request's completion), numbered from the program's start. The default run stops at the first one whose
word at `0x80100000` (the overlay window) is `0x14`, "title loaded", plus one more (`--margin 1`: the request that follows, so the
comparison also shows the PC does not diverge right after the overlay lands); `--checkpoints N` takes 0..N instead. [M] The default run
has six: frames 1366 (`main`), 1549, 1605, 1783, 1869 (the title chunk is in, `Game_stage` 1) and 1891. They are the frames of the study's
H.1 measurement, to the frame.

**The hash.** Per 4 KiB page of the 2 MiB (512 pages from `0x80000000`), 32-bit FNV-1a over the page's 32-bit little-endian words:
`h = 0x811C9DC5; h = ((h ^ w) * 0x01000193) mod 2^32`. In LuaJIT numbers are doubles, so the product is computed as
`x * 403 + (x << 24)` (`0x01000193 = 2^24 + 403`); a plain `x * 16777619` loses low bits (`tests/test_redux_ramhash.py` shows it).
`redux/ramhash_fnv.lua` is that implementation, `fnv1a_words` in `tools/pc/redux_ramhash.py` the Python reference, and the test runs the
Lua file under libluajit (the library Redux's Lua is) against the reference on synthetic pages. The PC side will use the same
definition; the JSON carries it as text and the comparer refuses a file with another.

**Determinism** [M]. Redux (BIOS not recorded, probably SCPH-7001) is deterministic at these moments, stacks and all: two boots give the same hashes for all 512
pages at all six checkpoints, and the same frames. `redux_ramhash.py` runs the boot twice by default and fails (`ramhash: FAIL (run 1
and run 2 differ at checkpoint N ...)`, naming the pages) if they do not: the comparison's premise. Cost ~1 min per run.

**A known word-level difference: `D_80098678[3]`** (4 bytes at `0x80098684`). The scene camera step `Camera_scene_step` (`src/main/camera.c`)
aims the camera through `Camera_build_orbit_matrix`, which copies four words of its vector argument into `D_80098678[0..3]`. On the fade path the caller
builds the vector on its stack and writes three words; the PS1 leaves the fourth unwritten, so `D_80098678[3]` receives whatever that stack word
held, while the PC's C writes 0 there (`vec[3] = 0`, a four-word local: an out-of-bounds read is not an option). If the comparison shows this
word differing, establish its last writer first (a write watchpoint on the word in Redux, or the PC's own trace): only a difference whose last
write came from the fade path's call can be this stack padding; a difference from any other writer is not explained by it and is a bug to chase. The
rule: no page is excluded for it; an exception, if one is ever needed, is one word defined by its last writer (a difference counts only when the
last write to the word came from the fade path's call), and the non-fade call of
`Camera_build_orbit_matrix` (its vector is the camera block's own words at +0x48, all written) keeps the word compared.

**What RAM looks like** [M] (`redux_ramhash.py` default; "EXE image" = ROCK_NEO.EXE's payload at its load address, zero elsewhere):

| checkpoint | frame | window word | pages equal to the EXE image / zero / other |
|---|---|---|---|
| 0 `main` | 1366 | `0x80010160` (LOGO's leftover) | 137 / 254 / 121 |
| 1 | 1549 | same | 133 / 222 / 157 |
| 2 | 1605 | same | 133 / 191 / 188 |
| 3 | 1783 | same | 133 / 189 / 190 |
| 4 title loaded | 1869 | `0x14` | 133 / 186 / 193 |
| 5 margin | 1891 | `0x14` | 133 / 184 / 195 |

At `main` the 121 "other" pages are the kernel area (`0x80000000-0x8000FFFF`: 0x80000000-0x80009FFF, 0x8000B000, 0x8000D000-0x8000EFFF),
the `.data`/`.bss` boundary page `0x80098000`, LOGO's leftovers in the stage window, and the top stack page. Pages change between checkpoints:
44 from 0 to 1 (kernel area, `0x80090000-0x800AD000`, `0x800B5000-0x800BCFFF`, the mode-0 primitive-buffer bases `0x801B8000` and `0x801D8000`, the stack),
24 to 58 at each later one; the title overlay lands between 3 and 4 (`0x80100000-0x80101FFF`, `0x8015B000-0x80161FFF`, MDT at
`0x80164000-0x80167FFF`).

**What is compared and what is not.** Compared: the EXE image (text and data), the bss, main's data areas written by loaded chunks and
by game code, and the stage window as loaded. Not compared, as ranges with a reason in `config/pc_ram_excluded.yaml` (its header
documents the format; a malformed entry is exit 2): the **kernel area** `0x80000000-0x8000FFFF` (BIOS tables; the HLE keeps its own
kernel block), the **stack region** `0x801F0000-0x801FFFFF` (native coroutine stacks differ). The study's other classes have no entry
yet: the **sound staging** class exists in the format but is empty (the two pages that change at the first CD request, `0x801B8000` and
`0x801D8000`, are the mode-0 primitive-buffer bases of `docs/pc-ordering.md`, "Game ordering tables and primitive buffers", so a missing write there is a graphics
bug until a sound writer is identified with its span and shown to be omitted by the approved stubs); the seven pointer externs (F) and the
kernel TCB records are single words inside pages the game writes with ordinary data, so they are masked per word once the 64-byte
narrowing exists, and **host-value** pages are listed only with evidence. A **rule in code** (`ramhash_compare.py`, `window_pages`; H.2
item 4): the stage overlay window `0x80100000-0x801B7FFF` is not compared while neither side's window word is a loaded chunk's id
(`0x14`, `0x13`), because before that Redux holds LOGO's stale bytes and the PC zero (the two words themselves may then differ: residue
versus zero). As soon as either side's word is a loaded id, both must hold that same id, and then **every** window page is compared,
including the pages the chunk does not cover: they are Redux's LOGO leftovers and show as differences (about 79 of 184 pages at the
title checkpoint [M]) until the PC reproduces them or the 64-byte/known-range step excludes them on independently established ranges.
An exclusion inferred from "Redux's hash did not change since checkpoint 0" is wrong (a chunk may restore the same bytes, and a PC that
misses that copy would match), so there is none. A page a chunk covers only in part also shows as a difference: the narrowing step's job.

**Commands.**
- `.venv/bin/python tools/pc/redux_ramhash.py` writes `build/pc/ramhash/redux.json` (and `run<k>.log`, the raw hashes), prints a
  line per checkpoint and ends `ramhash: PASS (checkpoints 6, pages 512, run-to-run identical)`. Needs `make`, `make disc`, `make redux`.
  Options `--runs`, `--checkpoints`, `--margin`, `--frames` (default 450: fewer leave the stage fading in and the smoke fails on a uniform
  screenshot), `--timeout`, `--out`, `--exe`, `--cue`, `--elf`, `--redux`, `--log`, `--no-lines` (below). It also writes `build/pc/ramhash/redux.lines.json`
  and `run<k>.lines.log` unless `--no-lines`. **Results are published all or nothing** (`redux_libcd.publish_output_file`, shared with the other tools: the destination
  must be missing or a plain file with one hard link and not a symlink, else exit 2 before any Redux process starts; the text goes to a fresh temporary file in the same
  directory, is fsync'd and renamed over the destination, so an interrupted or failed write leaves the previous file or none, never a partial one). A run removes the
  old `redux.json` and `redux.lines.json` **before** measuring, so a run that fails anywhere (smoke, log checks, run-to-run difference, publication) leaves no earlier result for
  `make pc-ramhash` to pick up; the lines file is published first and the page file last (a failure of either removes both), so a mixed pair never exists.
- `.venv/bin/python tools/pc/ramhash_compare.py REDUX.json PC.json [--excluded FILE]` applies the exclusions and prints, per checkpoint,
  `MATCH (N pages compared, M excluded: class count, ...)` or `DIFF <page ranges> (N pages of C compared; ...)`; last line
  `ramhash-compare: N checkpoints, M match, K differ`; exit 0 / 1 / 2. `--common` cuts both files to the checkpoints both have first (the summary line then ends
  `(common 0..C; first file has A, second B)`; `make pc-ramhash` uses it, since the PC run stops early). Each file must start at checkpoint 0 (kind `main`) and continue
  with contiguous `cd_finish` checkpoints 1, 2, ... (a truncated or misnumbered file is exit 2). Checkpoints are matched by number;
  kind and `Game_stage` must agree, and so must the window word unless both sides are unloaded (they say the two sides are at the same
  moment), the frame is not compared (the PC's is the virtual clock's).
  `--lines-redux FILE --lines-pc FILE` (the two line files; `--elf`, `--ovl-dir` for the names, `--max-ranges N`, default 24, `--report FILE` under `build/`
  with every range and every overlapping symbol name, published through the same all-or-nothing writer; a hard-linked or symlinked `--report` is exit 2 before anything is
  compared) narrow each DIFF to its differing 64-byte lines, see "Line narrowing" below. Each line file must hold **exactly** the checkpoints of the page file it goes
  with (checked on the whole files, before `--common` cuts them): a missing checkpoint (a MATCH nobody could check, or a DIFF without its lines) or an extra one (files
  from different runs) is exit 2. `make pc-ramhash` in line mode (`redux.lines.json` exists) requires the PC's line file: one missing after a run that wrote `pc.json` is exit 2, not
  a fall back to pages only.
- The JSON (`schema` 1): `side`, `hash` (algorithm, offset, prime, page size, pages, base, definition), `redux` (commit, mode, runs),
  `elf_sha1`, `selection`, and `checkpoints`, each `{n, kind: main|cd_finish, frame, state, window, stage, pages: [512 hex]}`.

**Line narrowing** (M7 ramline r1). The page is too coarse to name a cause, so every checkpoint also carries the hash of each 64-byte line (the
same FNV-1a 32 over 16 little-endian words; `redux/ramhash_fnv.lua` `line_hashes`, `redux_ramhash.py` `LINES_DEFINITION`, `ramhash.c` `pc_ramhash_line`).
Redux: the probe takes them at the same moment as the page hashes (Lua, 32,768 lines per checkpoint, the cost is in the hashing: the two-run
`redux_ramhash.py` takes about 100 s with lines, a little over a minute without), keeps them in memory and writes them in the final dump only (`MML_RAMHASH_LINES`
names the file; an error lands in the page log), `redux_ramhash.py` validates them against the page log (same checkpoint numbers, 512 x 64 hashes, an `end` line), checks the
runs identical and writes the compact `redux.lines.json`. Line hashes are stored for **every** page of every checkpoint rather than "for chosen pages", because which pages
differ is only known after the PC run and a second Redux run would double the time; the file is about 2 MB per checkpoint. The comparer narrows each DIFF checkpoint's pages
to line ranges `0xLO-0xHI (N lines): symbols`, the symbols being the sized symbols of `build/us/main.elf` (and, once the window holds the title/first stage, of
`ovl/st01.elf`/`st00.elf`, plus `support.elf`) the range overlaps: `name` when the symbol starts inside the range, `name+0xOFF` when the range starts OFF bytes into it
(at most three names per range and `--max-ranges` ranges per checkpoint are printed; the `--report` file has every range with every name). A page whose hash differs while every line hash matches is flagged `INCONSISTENT` (the line files do not belong to
the page files). Page exclusions stay page-granular; word-level ones are the `words:` masks ("Word masks" below).

**Attribution of the differences** [M] (`make pc-ramhash` on `88ad253`, 6 of 6 checkpoints reached, 0 match; diagnosis with scratch tools, not in the repository: a write
breakpoint of Redux over the ranges recording the last writing `pc`/`ra` per word, and `gdb` on `pc_game` for the PC values; single values only). The differing lines of
checkpoints 0 and 1 are all explained by these causes (counts are lines, 64 bytes; cp1 has 131 outside the excluded kernel/stack pages):
- **LOGO residue** (cp0: 32, every checkpoint: 32; cp4/5 in the window: 5,122). Redux's line equals its own checkpoint-0 line and the PC's is zero.
  *Measured* for `0x800F0000-0x800F07FF`: CD DMA channel 3 was pointed at `0x800F0000` 954 times between frames 722 and 1170, from `pc=0x800151CC`, which is code that
  exists there only while LOGO.EXE runs (ROCK_NEO.EXE overlays it later); the range's line hashes equal checkpoint 0's at all six checkpoints. *Not* established: who writes the
  range afterwards. The same breakpoint also saw 1,978 CPU stores into it (the first from `pc=0x801C0D88`, the last from `pc=0x80015214`) that were not individually attributed, so
  "no game code writes it later" is not claimed: unchanged *sampled* hashes do not exclude an intervening write that restored the same bytes (the limit stated at "Boot-rung RAM
  comparison" above).
  For the window the 13 ranges (`0x80108000-0x8010A23F`, ..., `0x801722C0-0x8018AFFF`; e.g. `0x80140000-0x80149FFF`, `0x80162000-0x80163FFF`) are a **supported hypothesis**, not an
  established fact: their lines equal Redux's own checkpoint-0 lines while the PC's are zero, and the title chunk does not cover them, so they look like LOGO's `CAPCOM20.STR`
  MDEC/STR buffers (the 16-bit pattern words `0x10841084`/`0x08420842` are in the partial lines). No writer trace or load-coverage evidence ties them to LOGO yet. Not excluded
  (proposal below), and nothing here is a ground for an exclusion by itself.
- **Kernel/BIOS state** (cp0: `0x80098730`; cp1: `D_80090EB8` and `D_80090EC0` (words written by BIOS routines at `0xBFC02240...` that the library's interrupt start-up calls),
  `D_8009AE30` (written by a kernel routine at `0x1440`, called from `SetPatchPad`), the event handles `Card_sw_event_ioe..18` and `Debug_exception_event_handle`): the handle values differ (Redux: the game's own
  first event, opened first by `func_80012938`, is `0xF1000005` and the first memory-card event `0xF1000000`; the PC's lowest-free table gives `0xF1000000` and `0xF1000001`); the
  BIOS's allocation order is not established (not modelled: `libkernel.c` marks it [A]) and the game only passes the values back. `0x80098730` is crt0's saved BIOS return address.
- **Library-internal state** (about 70 lines at cp1; class not in H.2, proposed `library-state`): words the Psy-Q library keeps in its own `.data`/`.bss` (SPU/SS init
  (`D_80090464...`, `D_800A33E0...`), the CD command queue (`D_80091B48`), the GPU command queue (`D_80097720...`), the pad patch table, `SsSetTableSize`'s tables `Sound_seq_table_buffer...`); the PC has no library
  code, so none of it is ever written (the writer is a library function in every case, found by the Redux trace; no library code was read).
- **Documented HLE deviations**: the 8 ordering-table first words (`D_800C0C74`, `D_800C0D04`, `D_800A4F50`...) written by `ClearOTag(R)`: the original links the last entry to a 5-word terminator
  at `D_800977D4`, the HLE to the table's end ("libgpu HLE"); at cp3+ the in-place rewrite of the VAB heads by `SsVabOpenHeadSticky` (146 words in each of the two heads at
  `0x8014B000-0x8014B83F` and `0x8014F840-0x8015007F`: word 2 of every 16-byte record of the table, 128 words, and word 3 of 18 of them: Redux holds small counters `0, 1, 2, 3...` where the head
  has `0xFFFFFFFF`; the PC's stub leaves the head untouched, "libsnd/libspu stubs").
- **Host values**: `D_800D9BCC`/`D_800D9BD0`, `VSync(1)` (the scanline counter: the game stores it every frame; PC `0xDEF0`, Redux `0xBB03` at cp1).
- **Timing** (m7-timing r1; scratch tracer, nothing kept; every figure below is a Redux (BIOS not recorded, probably SCPH-7001), `-interpreter` measurement): from cp2 on the loop-pass counters and the buffer parity differ: `Cd_state_ticks` (the CD-ready callback's counter),
  `D_80098934`/`D_800C0CC4`/`D_800C0D54` (the double-buffer base and the two list heads), `Moji_frame_counter` (`0x1C` against `0x1B`: one pass), because the PC reaches each
  `Cd_request_finish` one loop pass later than Redux (cp2: Redux pass 42, PC 43; cp3 131/132; cp4 174/175; cp5 185/186; cp6 194/195; cp1 is pass 14 on both). Common time base:
  Redux CPU cycles / 3763.2 = model ticks, Redux vblanks counted from `main`'s entry, the pass counted at the loop top (`0x80011ce8`, the `PC_HOOK(frame)` point) against
  `pc_cd_now`, `pc_clock_vblanks` and the hook's count. The labels agree for the whole of request 1 (enqueue pass 1, ReadN pass 3, first sector 4, last 13, finish 14, on both).
  **The measured CD event latencies agree** (this is all the agreement claimed): ReadN to first sector 122-123 ticks on Redux against the model's 122 = `2 * PC_CD_ACK_TICKS +
  PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_2X` (the first response, then 2 sector periods, for the Setloc + ReadN call), the reposition 1800 ticks = `PC_CD_REPOSITION_PERIODS` 30
  periods, a sector 60 ticks, sector counts and Setloc LBAs identical for all six requests. The finish is a different matter and does **not** agree: request 2's ReadN-to-finish is
  8098.6 ticks on Redux (`8099.5 - 0.9`) against 8400 on the PC, 301.4 ticks (two vblanks) apart. That interval is the game's own finish scheduling (the frame-driven loader's
  state machine, `Cd_state_read_chunks` state 3 then 4), not the drive's response, and it is the difference under investigation. The 0-1 frame gap (35 against 183) is Redux's
  BIOS memory-card wait (Redux's BIOS, probably SCPH-7001) before pass 1 (`pc = 0xBFC09xxx`, about 148 vblanks), BIOS time the PC does not have. The first pass-label divergence is request 2's sector callbacks
  (Redux pass 22, PC 23). **Supported explanation: the game's per-pass CPU time and the placement of callbacks relative to it are not modelled.** On Redux a vblank wakes the loop,
  the zero store of `Frame_vsync_count` comes about 5.4 ticks later, the pass's work takes 3.7-5.2 ticks (up to 60) and `ReadN` is issued 8.5-9.4 ticks after a vblank; on the PC
  ordinary CPU work takes no model time and is never interrupted asynchronously (only calls that advance the clock deliver callbacks: `VSync(1)`, CD polls, blocking CD commands,
  `pc_clock_advance`; the work's 1-tick `VSync(1)` and CD polls are all it spends), and `ReadN` is 1 tick after the vblank. On Redux 64 of 693 ready callbacks (9%) land inside a
  work window, i.e. between two statements of a pass; in the PC run measured here every ready callback arrived in the idle wait at the loop top (an observation of that run, not
  a guarantee: a callback can be delivered inside a pass by any call that advances the clock). A sector, `Pause` and the sync callback that arrive late in a pass can therefore sit
  before the loop top on one side and after it on the other. A replay with the measured per-pass delays charged (8 ticks at wake, the measured work at the top, scratch patch to
  `hooks.c`, reverted) made all of request 1 and request 2's sector callbacks agree and moved the first difference to cp2's finish; a one-off extra delay in pass 41 did not move
  it, and the RAM hashes still did not match (differing lines at cp1..4: 131/135/140/5332 before, 131/132/137/5329 with the replay). **Not established**: what orders the remaining
  finish difference (no event-order comparison or interleaved replay resolved it), and what timing granularity exact agreement needs (a per-pass constant, the measured delays
  at other sites or the work interleaved with the callbacks are all untested or insufficient so far). Also: Redux's vblank is 564,404 cycles = 149.98 ticks (564,404 / 3763.2), the
  model's 150; that is this cycle-counter observation, kept apart from the NTSC approximation in "Clock and pad". No psx-spx statement is contradicted; the question (compare
  timing-dependent words differently, model a per-pass CPU constant [A], replay Redux's pass timing in a test mode, or compare at state-based moments) is the user's; a constant
  or a replay is a hypothesis to measure, not a known fix. The writers `Cd_ready_cb_ring`, `Game_run_frame_loop`, `Moji_run_windows` are plain game code doing what the data says.

**The same lag in the Jev cross-check** (m7-jevdiv r1; every figure from `replay build/pc/jev/dry-default-xc12k/script.txt` on both backends). The first behaviour difference the Jev player found (pass 5205, the first `stun`: the knock-back yaw
3704 on Redux, 3960 on the PC) is not a bug in the hit code. `Player_hit_react` (`src/main/actor_actions.c`) turns the player by `rand() & 0x100` - 0x80, so the hit is -128 or +128 by one draw. The `rand()` results are the same sequence on both
backends (the 2,196 draws up to the hit are equal, value by value), but the two consume it differently: from the stage's first actor update on, Redux draws 14 numbers a pass (the per-frame wrappers `func_8010226C`, `func_801062EC`,
`func_80104864` each draw once per actor) one pass earlier than the PC, so at the hit Redux is at draw 2,181 (5178, bit 0x100 clear: -128) and the PC at 2,167 (8522, bit set: +128). The cause is the lag above, once more: the 14th
`Cd_request_finish` (the stage's data) comes at pass 4482 on Redux and 4483 on the PC (`cd` 14 and the Game_work state byte 3 appear one state line earlier on Redux; every line of passes 4460-4492 is equal otherwise), and the actors'
updates start one pass later. Nothing shows in the player's state until a draw matters. **Proof:** a scratch patch (not kept) that skips 14 draws at the PC's first actor update makes the strict `replay --compare` of the script against Redux `SAME to pass 5230` over that window (71 state lines, step 1; unpatched, the same window agrees only to pass 5204). In the long patched run (whole script, step 6) x/y/z/yaw/hp/gmode/stun/lock/fire then agree from pass 4500 to ~6480, through the fight and the death at pass ~6000 and the game-over screen, but
that is field agreement, not a strict `SAME`: `cd` still differs at three sampled passes (4776, 4848, 4950: a finish a pass later on the PC), `txt` differs at 58 sampled passes between 4500 and 6480 (first at 4560, PC 1388595 vs Redux 1388596: the text-position lag of the cross-check section in `docs/emulator.md`), and the finish transition itself
differs before 4500. The evidence points to no correction in the hit code or the random generator; the discrepancy that remains open is the timing model (the finish lag above), whose cause is still undetermined. The remedies the timing paragraph lists (a per-pass CPU constant, a replay
of Redux's pass timing, comparing at state-based moments) are possible experiments, not known fixes: this experiment moves the random state, not either timing model, so it cannot say which one would remove the 14-draw offset. A second, independent difference follows in the same replay: after the death the game-over scene (`Game_over_state`, main state 9) steps on from its step 4 when the pad word
has bit 8 or `Sound_seq_slot_is_playing(0)` (`SsIsEos` of the jingle) answers 0; Redux steps on at pass 6481 (the script has no START there, so the jingle's end), the PC's sequence "never reaches its end by itself" (`SsIsEos` stays 1, "libsnd/libspu stubs", retired by the sequencer D9), so the PC
waits at step 4 for START. Both are one-pass or sound-model limits, not game-code bugs.

**Cause of request 14's lag (m7-cdlag1 r1, 2026-11-11):** the CPU time of the chunk loader's own work, not the drive. Request 14 is a `Cd_state_read_chunks` load whose
state 3 empties the sector ring each pass (`while (Cd_ring_flags[slot] == 1)`). The sectors arrive at the same intervals and in the same counts on both backends.
In pass 4480 Redux spends about 7 ticks on the byte-wise copy of a type-0 record's last 1,515 bytes, and the end-marker sector's interrupt (vblank + 16.1 ticks,
7.3 after `Cd_supervise` began) lands during it, so the loop takes the marker in that pass. On the PC the copy takes no model time and the marker (vblank + 4,
3 ticks after `Cd_supervise`) waits a pass. A scratch charge of 17.9 cycles a byte for that loop (reverted) moves finish 14 alone to Redux's pass and makes the
player fields agree to the death (pass ~6480) with nothing else of the jevdiv replay or `make pc-ramhash` (6 of 6) getting worse. The charge needs a `PC_HOOK` in
`Cd_state_read_chunks`'s PC body: game code, outside `src/pc/`. Figures and the four differences left are in `docs/emulator.md`, "Why the PC finishes request 14 a pass late".
Finish 15 (pass 4549 on Redux, 4550 on the PC) is late for a different, known reason: it is a `Cd_state_read_range` XA read (Setmode, Setfilter, Setloc,
ReadS and the finish in one Redux pass), and the PC's first ReadS response carries the Seek bit, the kept psx-spx deviation of "Same-moment frames" (the door
scene). Finishes 16-20 (m7-cdlag2 r1): XA reads 16-19 are late by the same Seek bit, and the lag grows by one a clip (the text command
`Moji_cmd_8F_cd_load` tests the same status byte, so it enqueues the next clip a pass later each time); 20 (a Pause the text issues) inherits +5. In scratch,
the byte charge, the Seek bit dropped and the thread time of `func_80012C80` in passes 4119/4120 (charged as Redux spends it) give every finish 1-15 and
every jev field from pass 142 to 6480 equal to Redux. Figures, the per-finish table and what a timing model needs: `docs/emulator.md`, "Why finishes 15-20 are late".

Next (user's call, with the timing paragraph's options as possible experiments): until the finish lag is understood and modelled, the measured agreement of the default-preamble script is the unpatched window 5160-5230 to pass 5204 and, with the scratch draw skip, the strict `SAME` over 5160-5230 plus field agreement in x/y/z/yaw/hp/gmode/stun/lock/fire to pass ~6480 with the `txt` and `cd` differences above; whether a per-pass CPU constant or a Redux pass replay would give a longer strict agreement is untested. The sequencer (D9) would end the game-over jingle. A press script that gives START in the GAME OVER screen avoids the second difference.

**The CPU-time switch: `pc_game --cd-timing cpu` (m7-cdlag3 r1, m7-cdlag4 r1; the default since 2026-11-11, the user's decision, m7-cdflip1:
"The default since 2026-11-11" below).** Behind one switch, `--cd-timing off|cpu`
(default `cpu` since 2026-11-11; `off`, the behaviour above, was the default until then and stays for comparisons; `jev_play.py --cd-timing`, `frame_run.py --cd-timing`, `ramhash_run.py --cd-timing` pass it on), the PC clock charges
game CPU time as m7-cdlag1/cdlag2/cdlag4 measured it on Redux (`-interpreter`, one constant each in `src/pc/runtime/cpu_time.h`, in tenths of a cycle, carried to whole
model ticks of 3,763.2 cycles): `PC_HOOK(cpu_threads)` after `func_80012C80` in the main loop, 0.7 ticks a pass (the quiet-pass thread time),
`PC_HOOK(cpu_copy_byte)` in `Cd_state_read_chunks`'s three byte-copy loops, 17.9 cycles a byte, and (cdlag4) `PC_HOOK(cpu_clear_word)` in `Memory_range_zero`'s word
clear, 7 cycles a word, and (m7-inphase2) at `PC_HOOK(cpu_threads)` 684 cycles for each GTE RTPT run since the previous pass (`pc_gte_rtpt_count`,
below), and (m7-inphase4) in `Cd_state_read_chunks`'s ring loop `PC_HOOK(cpu_sector_copy)` after each whole sector `func_800176DC` copies (3,725
cycles) and `PC_HOOK(cpu_vab_body)` after each sector of a sound bank's body sent to the SPU (6,638 cycles; "Main Gate's pass 5088, closed"
below), and (m7-inphase6) `VSync(1)` 65 cycles instead of its whole tick, with the loop head's library calls at their Redux cost (`DrawSync`,
`ResetGraph(1)`, `PutDispEnv`, `PutDrawEnv`, `DrawOTag`, `ClearOTagR`; "VSync(1) and the loop head's library calls" below); the same switch hides the drive's Seek bit (`pc_cd_set_seek_bit(0)`,
`src/pc/cd/cd_drive.h`: Read from a read's first response, as Redux shows it, cdlag2's variant). The hooks are PC-only (`PC_HOOK`; the three functions are
`INCLUDE_ASM` on the PS1 side). Measured off against on (same cards and presses; Redux references as named; "cdlag3" is the switch with the first two charges,
"cdlag4" adds the clear):

| item | off | on, cdlag3 | on, cdlag4 |
|---|---|---|---|
| CD finishes, cdlag2's 1,227-press script (Redux: 14, 42, 131, ... 5114, then 6027, 6096, 6137) | 1-21 each 1-5 passes late; 22-24 at 6551/6609/6612 | 1-9 and 13-21 equal; 10-12 one pass early (4227/4251/4256 against 4228/4252/4257); 22-24 at 6143/6201/6204 | **1-24 equal** |
| strict cross-check (`jev_play.py replay --compare`, every field of the state line) against Redux 4100-4400 (step 1: every pass compared) and 4400-12000 (step 2: cdlag3's `rx12k.log` samples the even passes 4400, 4402, ..., so a first difference from 4400 on is the first *sampled* one and the odd passes are not observed) | differs from 4120 (the New Game start a pass late); from 4400 on: `rand_calls` 4400, cd 4482, txt 4550 | differs from 4228 (finish 10 a pass early); from 4400 on: `rand_calls` 4402, x/z/yaw 5334-5336, hp 5430, cd 6028, txt 6138 | **SAME 4100-4400** (301 passes, every pass) **and at the 1,041 sampled even passes 4400-6480** (the 1,040 odd passes between are unobserved); first sampled difference 6482: Redux leaves GAME OVER at 6480 (cd 25), the PC stays there (the jingle end, "The same lag in the Jev cross-check" above), so the death at 6026 with hp -2 is Redux's |
| save seals (`pc_play_savepoint.press` from `sp4-before.mcd`, `pc_play_savepoint_load.press` from `sp4p.mcd`, each against Redux's card) | 112 bytes differ (each save) | byte-identical (both saves) | byte-identical (both saves) |
| stage-picture lag, 84 moments of 28 stage cards (stagepic1's cd lag: the PC pass of each moment's `cd:N+K` minus Redux's) | stage 5: 4/14/14 passes, stage 18: 2/2/2 | 74 moments 0, 9 at -1 (stages 0, 6, 28), 1 at +2 (stage 29) | **80 at 0**, 3 at -1 (stage 6), 1 at +2 (stage 29, +5,000: after the game over, as before) |
| P4 (closed-loop script in step with Redux, every field) | to pass 4119 | to pass 4227 | **to pass 6480** |
| `make pc-frame` | 13 moments, 6 match, 7 acknowledged | 4 match, 7 acknowledged, 2 unexpected (load-black, load-last-agree: finish 11 a pass early) | 7 match, 4 acknowledged, 2 unexpected: load-black, load-last-agree and load-first-slip MATCH (load-first-slip's timing ack is no longer needed); the display buffer now agrees at door-pre/a/b/end, so door-a and door-b are compared at the same moment instead of against each other (155 / 438 px, not attributed) and door-pre/door-end keep 70 / 52 px with their state words agreeing |
| P9's input-phase edge (p9drift1's tree-actual route) | UP reaches game logic in pass 6346 (Redux 6347) | the same: 6346 (all 11 finishes of the route Redux's) | the same: 6346 (the 11 finishes unchanged) |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 | PASS 6 of 6 |

**The cdlag4 model: what the thread time depends on** (m7-cdlag4 r1; scratch Redux Lua over the same script to pass 7000, nothing kept: `func_80012C80`'s
cycles per pass, each thread slot's `ChangeTh` span, the primitive bytes queued (`SCRATCHPAD(0x70)`), the `rand()` draws, the Main state, an instruction
histogram of chosen passes and every call of the word clears). The thread time is 0.4-57 ticks in the title and menu, 0.4-135 around New Game, 0-150 (median
116) in play, plus one 2,098-tick pass (4253, the stage's map set-up, `Stage_idx_hed_init` and `Light_bake_item_faces`). An **oracle replay** that charged
Redux's own per-pass thread time (scratch, reverted) put finishes 1-24 on Redux's passes; charging it only in passes 4100-4130 did the same, and charging it
everywhere but 4119/4120 (28.1 and 12.4 ticks) left 10-12 a pass early, while the play-phase time and the 2,098-tick pass moved no finish. Passes 4119/4120
queue no primitive and draw no `rand()`: 77% and 92% of their instructions are `Memory_range_zero` clearing 11,626 and 6,144 words (the New Game start), and
every one of the 72 calls in the 7,000 passes costs exactly 7 cycles a word (78,452 words, 549,164 cycles; all inside the thread pass; `Memory_range_clear`'s fill
is never called). **Predictor:** words cleared, 7 cycles each, on top of the 0.7-tick base. Its error: 22.3 against 28.1 ticks in 4119, 12.1 against 12.4
in 4120; over all passes the base-plus-clear model is as far off as the base alone outside the clears (median error 37 ticks, 116 in play), since play's
work is not a clear. A fitted play term was tried (primitive bytes and `rand()` draws: 15.2 cycles a byte, 24,065 cycles a draw, base -8,788, so median error
16 ticks, play 6, worst 65); in the oracle replay it changed no finish, so it is not kept (two fitted coefficients, one a proxy for actor work, and a
second hook before `func_80012C80`).

**Cost of flipping the default** (cdlag4): nothing for a player (the window is paced by the audio sink; the switch moves virtual time inside a pass).
One line in `pc_main.c` (the option's default). `make pc-frame`: drop load-first-slip's timing acknowledgement (now MATCH) and rewrite four: door-pre and
door-end lose their state words (buf/db/sy agree), door-a and door-b become same-moment comparisons whose 155 / 438 px have no attribution yet (a renderer
split like stagepic1's is needed before they can be acknowledged). `make pc-ramhash`, `make pc-vram`, `make pc-test`, the functests and `pc_cdtest`: none
(the setting is `pc_game`'s; the functests keep the hooks off). Documentation figures measured with the switch off (the Jev cross-check windows above,
stagepic1's lags, p9drift1's off figures) would be stale. Whether the PC clock should charge CPU time is the user's decision.

**The input-phase edge and ahead1's A2/A4 with the switch on** (m7-inphase1 r1; no code change: the switch is cdlag4's; scratch Redux Lua over the
main loop (`0x80011CE8` top, `0x80011D04` wake after the vsync wait, `Pads_update`, `func_80012C80` entry/return, the closing `DrawSync(0)`, the
loop end, the libcd calls and `Cd_ready_cb_ring`), gdb on `pc_game` for the same points, nothing kept; Redux `-interpreter`, SCPH-7001 (US)).
- **A2** (ahead1's four story cards, the six Continue presses, `Game_work` read at every loop top 1-5300 against ahead1's Redux watch): off,
  every card first differs at pass 82 (the sound slot, the CD lag above). On: Cardon and Lake are equal at all 5,300 passes, every CD finish on
  Redux's pass; Main Gate differs at one pass only (5088, `Game_work` +0x1DA..+0x1DE, a sound slot written a pass apart; not attributed);
  Clozer's finish 11 comes at pass 5065 on the PC against 5066 on Redux and `Game_work` differs from 5067.
- **A4** (Redux's own press script of each walk replayed on the PC, every observed state line from 5300 against Redux's): on, Cardon (802 of
  802) and Lake (974 of 974) are **equal in every field including `rand_calls`** (off: Cardon `txt` 7556, Lake x 8078, `rand_calls` from
  5300/5312). Clozer keeps its pass-8156 split (x/z/yaw 813/9868/292 against 786/9894/220); `rand_calls` first differs at 5354 (off 5318).
- **Clozer's finish 11: the vblank period.** The read is ReadN at pass 4975 to the last sector and `Pause` in 5064/5065, 415 sectors on
  both sides; the first-sector latency (122.9 / 122 ticks) and the 60-tick sector period agree. The last sector comes 10.9 ticks after
  `Pads_update` of pass 5064 on Redux, after that pass's end (its work, `Pads_update` to the loop end, is 9.2 ticks), so the finish falls in
  5066; on the PC it comes 3 ticks after, before the next top, so the finish falls in 5065. Most of the 7.9-tick difference is the vblank
  period: Redux's vblank is **564,398 cycles = 149.978 ticks** (measured over 605 frames here and 3,795 on the tree route; the 564,404 of
  "Timing" above agrees), the PC's 150, so over the 178 vblanks of this read the PC's passes run 3.9 ticks late against its sectors; the
  rest is ReadN's issue time (3.0 ticks after `Pads_update` on Redux, 1.0 on the PC) and the latency's 0.9. A scratch build (reverted) with
  a 149.978-tick vblank under the switch put Clozer's finishes 1-11 and all 5,300 `Game_work` passes on Redux's and moved its first
  `rand_calls` difference to 8312; it left cdlag2's script unchanged (finishes 1-24 and all 12,000 state lines identical to cdlag4's run),
  Cardon, Lake and Main Gate unchanged, the 8156 split and P9 unmoved. **Not landed:** psx-spx gives 263-line NTSC as 59.826 Hz (150.43
  ticks), and "Clock and pad" takes 60 Hz (150); Redux's 60.009 Hz contradicts psx-spx, so following Redux here is a fidelity decision
  for the user (the gpu-fidelity rule: a Redux/psx-spx contradiction is an acknowledged deviation). Size if chosen: S, about 15 lines
  (a carried fraction in `clock.c`'s boundary step, the constant in `cpu_time.h`, the switch's tests), plus re-measuring this table.
  **Acknowledged deviation** (the user, 2026-11-11 11:25): the vblank stays 150 ticks and Clozer's one-pass-early finish 11 is acknowledged until a
  real-console measurement exists ("The default since 2026-11-11" below).
- **P9 and Clozer's 8156: passes longer than two vblanks.** The loop waits at its top until `Frame_vsync_count` reaches `scratchpad[1]`
  (2 in all passes measured), then reads the pad. A press set at the top of pass N reaches the pad at the next vsync; it is read in pass N
  only when that top waits for a vsync. On the tree route (Redux passes 5000-6870) 339 of 1,870 tops do not wait: the pass before ran
  259-2,424 ticks of work from its wake (every top that waits follows at most 294), almost all `func_80012C80` (the threads; the closing
  `DrawSync(0)` waits 0-5 ticks, the rest of the pass 4.4 on average, at most 18). Of the 58
  pad edges, the 48 Redux takes in the PC's pass include 47 that waited; **all 10 it takes a pass later (6346 UP, 6364, 6478, ... 6508) follow
  a pass of 312-337 ticks**; the PC charges 0.7 ticks (plus clears and copies), so its top always waits and the press is read at once. An
  oracle (scratch, reverted: Redux's per-pass wake-to-end time charged at `PC_HOOK(cpu_threads)` for passes 5000-6870) put 57 of 58 edges
  on Redux's passes (the one left: the consumed mask goes 0 to 512 at Redux pass 6502 and at PC pass 6503, the PC a pass late). Clozer's walk: 26 of 200 Redux tops (8000-8200) do not wait, and
  the first input edge that differs is 8150 (pass 8149: 303 ticks), six passes before the 8156 observation. Moving the press to the next
  vsync on the PC would not help (the PC's top always waits); the thread time of play passes is what decides, and cdlag4's predictors miss
  it by a median 16-37 ticks against a threshold near 260-295 ticks that the 10 passes before the late edges (312-337) cross by 18-43. **Proposal** (not narrow, not landed): a play-phase
  thread-time model good to a few ticks near 300: per-actor-handler cycle costs measured on Redux and charged at the dispatch
  (`PC_HOOK` in the thread/actor dispatchers, a table per handler and per state), validated by the oracle's 57/58 and by A4; L, 2-4 days,
  300-600 lines with the Redux measurement tooling and tests. Until then an input-driven comparison (Jev, P9, ahead1's walks) agrees only
  where no pressed pass follows a pass longer than two vblanks.

| item (switch on unless named) | cdlag4 = this task (no code change) | scratch: + 149.978-tick vblank (not landed) |
|---|---|---|
| A2 `Game_work` 1-5300 (off: all four cards from pass 82) | Cardon, Lake equal; Main Gate 1 pass (5088); Clozer from 5067 (finish 11 a pass early) | Cardon, Lake, Clozer equal; Main Gate 1 pass (5088) |
| A4 Redux script on the PC, every state line from 5300 | Cardon 802/802, Lake 974/974 equal; Clozer x/z/yaw 8156, rand 5354 | the same; Clozer rand 8312 |
| P9 tree-actual input edges (Redux 58) | 48 on Redux's pass, 10 a pass early (6346 first) | the same |
| cdlag2's script, finishes 1-24 and the 12,000 state lines | 1-24 equal (the cdlag4 rows above stand) | identical to cdlag4's run |

**The threads' RTPT charge: play passes over two vblanks** (m7-inphase2 r1; scratch Redux Lua over the tree-actual route 5000-6870, the Clozer walk
5000-8300 and P4's first fight 4400-6600, `func_80012C80`'s cycles per pass and the main-loop points above, gdb and a reverted stats patch on `pc_game`
for the PC's GTE commands, primitives and calls per pass; nothing kept). Redux's thread time in a play pass is close to linear in the number of GTE RTPT
commands the PC runs in that pass (on all three routes every RTPT runs inside `func_80012C80`): over the tree route R² 0.982, median error 4.4 ticks;
NCLIP, RTPS, MVMVA, primitive and call counts add little near the threshold. Fitted through the 0.7-tick base the cost per RTPT is 683.7 cycles on the tree
route, 719.6 in the fight, 707.0 on the Clozer walk (pooled about 698); it stands for the whole polygon path (transform, NCLIP, OT insert, primitive), not
the command. **Landed:** `PC_CPU_RTPT_DECICYCLES` = 684 cycles in `src/pc/runtime/cpu_time.h`, charged by `pc_hook_cpu_threads` through
`pc_cpu_time_charge_n` on the RTPT count since the previous pass (`pc_gte_rtpt_count`, `src/pc/gte/gte_state.h`; read while the switch is off too, so
switching it on charges no backlog). **Classifier:** a pass is long when the next loop top does not wait for its vsync. Confusion over the 7,367
tops of the three routes (rows Redux, columns PC; wait / long):

| cost per RTPT | Redux waits: PC waits / PC long | Redux long: PC waits / PC long | tree-route edges on Redux's pass (of 58) |
|---|---|---|---|
| 0 (cdlag4) | 6,936 / 0 | 431 / 0 | 48 |
| 650 cycles | 6,907 / 29 | 27 / 404 | 57 |
| **684 (landed)** | **6,875 / 61** | **10 / 421** | **57** |
| 698 (pooled fit) | 6,818 / 118 | 3 / 428 | 56 (6574/6575 a pass late) |

At 684 the tree route is 1,486 / 44, 2 / 337, the fight 2,199 / 0, 0 / 0 (no long pass on either side) and the Clozer walk 3,190 / 17, 8 / 84. The false
long passes are near the deadline (Redux about 270 ticks of thread time against about 279 predicted): Redux's effective deadline itself moves (tops
that do not wait follow 259+ ticks from the wake, tops that wait up to 294), most likely the vblank interrupt's latency, which the PC does not model.
The 2,421-tick stage set-up pass (5087, no RTPT) is not modelled and moves no edge. Measured with the switch on (cards, presses and Redux references as in
the tables above):

| item | cdlag4 (inphase1's column) | + RTPT charge (inphase2) |
|---|---|---|
| P9 tree-actual input edges (Redux 58) | 48 on Redux's pass, 10 a pass early (6346 UP first) | **57**: all 10 on Redux's pass (UP in 6347 = Redux); one other edge goes a pass late, the consumed mask 0 to 512 in 6503 against Redux's 6502 (the one the oracle left) |
| Clozer walk input edges 8000-8200 (Redux 3) | 2 (8150 a pass early) | **3** |
| A4 Clozer, Redux's script on the PC, every state line from 5300 (662) | x/z/yaw split from 8156 (813/9868/292 against 786/9894/220), `rand_calls` from 5354 | **662 of 662 equal** outside `rand_calls`; `rand_calls` from 5354 (the vblank period above) |
| A4 Cardon / Lake | 802/802, 974/974 equal | the same |
| CD finishes, cdlag2's 1,227-press script | 1-24 equal | 1-23 equal; **24 a pass early** (6136 against 6137: the 150-tick vblank, below) |
| strict cross-check, every pass 4100-4400 and the sampled even passes 4400-6480 | SAME | SAME (finish 24 shows only at the unsampled pass 6137); first sampled difference 6482, as before |
| P4, the fight's same-moment range | to pass 6480 | the same (no long fight pass on either side) |
| save seals (both saves against Redux's cards) | byte-identical | byte-identical |
| 84 stage moments (28 stage cards) | 80 at 0, 3 at -1, 1 at +2 | the same (every card's CD finish passes identical to cdlag4's) |
| `frame_run.py --cd-timing cpu` | 7 match, 4 acknowledged, 2 unexpected (door-a/b 155 / 438 px) | the same |
| `ramhash_run.py --cd-timing cpu` | PASS 6 of 6 | PASS 6 of 6 |
| switch off: `make pc-ramhash` / `make pc-frame` / `make pc-vram` | 6 of 6 / 13, 6, 7, 0 / 98, 44, 54, 0 | unchanged |

**[R] Gameplay-thread timing under R4 (CD-Q1, 2026-11-28).** A replacement gameplay charge or phase must come from Redux measurements without a fitted
constant or route/pass tuning. Preserve the original setup charge rates, the 150-tick vblank and all comparisons, observers and tolerances. The final
tip must pass all 373 default release milestones. The charged default still requires the complete charged chain. In the train measurement in
`docs/pc-p9.md` (m7-cdphase9), the charged PC spends 21–36 fewer ticks in the threads than Redux on passes 5738–5743. The RTPT counts agree on
5738–5742. Redux spends 80 ticks before scene drawing on 5742 without an RTPT. R4's 684-cycle RTPT charge (inphase2's Redux regression) assigns
about 73 ticks to the 401 actor-draw RTPTs (401 × 684 cycles ÷ 3,763.2 cycles per tick = 72.89 ticks). Redux takes 34 ticks for those RTPTs.
A diagnostic replay of Redux's measured durations restores the input boundary only when started in the lead-in. The measure
therefore supports tracking simulation and drawing work separately and verifying the accumulated phase. R4's runtime calibration stays in force.

**Finish 24: the vblank period** (inphase2 review fix; scratch Redux Lua and gdb on `pc_game` at the main-loop points above, nothing kept). The read is
issued in pass 6097 (`CdControlB` 6) and the last sector's callback issues `Pause` (`CdControl` 9); the finish is seen in the pass after the one in which
`Pause` is issued. On Redux (ticks from each pass's wake) the read goes out 5.4 after the wake of 6097, `Pause` comes 11,403.7 later, the 76 vblanks to the
wake of 6135 take 11,398.4 (149.978 each), so `Pause` falls 10.7 after that wake, while pass 6135 ends 9.5 after it: a margin of 1.2 ticks, and the finish
falls in 6137. The margin is smaller than the vblank period's drift over the same 76 vblanks (0.022 x 76 = 1.67 ticks): with every Redux span kept and a
150-tick vblank, `Pause` would fall 0.47 ticks before the top of 6136 and the finish in 6136. So under the 150-tick vblank the PC's finish 24 is in 6136
whenever its other spans are right; cdlag4's 6137 came from spans that were short on both sides of the edge and cancelled (PC, from the wake: the read
2.0 after it, `Pause` 11,402 later, 11,400 to the wake of 6135, so `Pause` 4.0 after that wake, and pass 6135 ends 5.0 after it; the side that wins
depends on the carried fraction of the charges, which the RTPT charge of earlier passes changed). A scratch build (reverted) with Redux's
149.978-tick vblank under the switch and the RTPT charge kept puts finish 24 in 6137 with a PC margin of 2.0 ticks and leaves finishes 1-23
unchanged. Charging the pass's time outside the threads (inphase2's sized next step) would not help: the 6-tick tail after `Cd_supervise` makes the
margin smaller, not larger. **Acknowledged deviation** (inphase3 review fix, m7-cdflip1 r1): the user's decision of 2026-11-11 11:25
(`docs/lane-rules-route.md` [R4]) keeps the 150-tick vblank (Redux 149.978 and psx-spx 150.43 disagree) and acknowledges Clozer's one-pass CD finish 11 until a
real-console measurement exists. Finish 24 has the same measured cause (76 vblanks at 150 instead of 149.978 ticks) and is acknowledged on the same
terms by the orchestrator's explicit revision of that acceptance, "Orchestrator 2026-11-11 12:25, applying that vblank decision (m7-cdflip1 question 1)"
(`docs/lane-rules-route.md` [R4]; full text `docs/lane-rules-history.md` `### R4`; master f4901034e): PC 6136 against Redux 6137, `cd` 24 against 23 at pass 6137; the RTPT charge
stays and there is no runtime deferral. Neither of inphase2's review's alternatives
fits that decision: at 150 ticks the finish falls in 6136 whenever the PC's spans are right (above), so holding it at 6137 would need spans
that are wrong on both sides again, and deferring the RTPT charge would give back what it bought (P9 on Redux's pass, 57 of 58 tree edges,
Clozer's 8156 split, A4 Clozer equal). Nothing is landed for it.

**The last edges with the switch on** (m7-inphase3 r1; no code change: the switch is inphase2's; scratch Redux Lua and gdb on `pc_game` as above, a
scratch build (reverted) with Redux's 149.978-tick vblank under the switch, nothing kept; measured on the merged tree e2da73fb7). Four edges were left:
- **Finish 24** (6136 against 6137): the vblank period, above.
- **The tree route's one edge** (consumed mask 0 to 512, PC 6503 against Redux 6502; the press is set at the top of 6502): the phase of a chain of
  passes over two vblanks. Redux's tops 6497-6502 do not wait; the top of 6502 comes 1.8 ticks before a vblank, and that vblank's interrupt (5.5
  ticks) lands between `DrawSync(0)` and `Pads_update` (7.2 ticks after the top), so the press is read in 6502. On the PC the top of 6502 comes
  21.5 ticks before the vblank (each of 6499-6501 is 6-7 ticks longer than Redux's, from a chain start that differs), so `Pads_update`, a tick after
  the top, comes first. The vblank period does not move it (scratch: 6503). It is the RTPT predictor's per-pass error summed over the chain, plus
  the vblank interrupt's cost, which the PC does not charge; no narrow fix. Size: the play-phase model of "P9 and Clozer's 8156" (L) with the
  interrupt's cost (about 5.5 ticks a vblank inside the work) charged at the vblank; the oracle left this edge too, so the interrupt part is needed.
- **Clozer's `rand_calls`** (first difference 5354): the vblank period. With the scratch vblank all 662 A4 lines are equal in every field,
  `rand_calls` included (inphase1, without the RTPT charge: 8312).
- **Main Gate's pass 5088** (A2, `Game_work` +0x1D8..+0x1DE): a CD copy a pass apart, partly. On the PC `Cd_state_read_chunks` (the CD loader's
  byte copy) writes +0x1D8..+0x1DF at the end of pass 5088; on Redux +0x1DA..+0x1DE already hold their values at the top of 5088 and +0x1D8
  follows by 5089. The vblank period does not move it (scratch: still 5088 only). **Closed by m7-inphase4** (the ring loop's per-sector CPU
  time; "Main Gate's pass 5088, closed" below).

**Strict cross-check at step 1** (`jev_play.py replay --compare` against a new Redux run of cdlag2's 1,227-press script at step 1, 4100-6482, every
pass observed): every field but `cd` is the same at all 2,382 passes 4100-6481 (the tool leaves `cd` out: the two counters differ by design); the
`cd` field compared separately differs at 6137 (finish 24) and 6481 (finish 25, Redux leaving GAME OVER at 6480, the jingle end); with the scratch
vblank only at 6481. The tree route at step 1 is the consumed mask at every pass 5000-6870: 1,869 of 1,870 passes the same (6502).

| item | off | on, inphase2 (= this task: no code change; re-measured on the merge) | on + 149.978-tick vblank (scratch, not landed) |
|---|---|---|---|
| CD finishes, cdlag2's script (Redux 14, 42, ..., 5114, 6027, 6096, 6137) | 10-20 each 1-5 passes late, 13 and 21 equal (step 1 from 4100); 22-24 at 6551/6609/6612 | 1-23 equal; 24 in 6136 | **1-24 equal** |
| strict cross-check, every pass 4100-6481, all fields but `cd` | from 4120 (2,087 of 2,383 lines differ) | **SAME** to 6481; `cd` at 6137 and 6481 | SAME; `cd` at 6481 |
| P4 (the same script in step with Redux) | to 4119 | to 6481 | to 6481 |
| save seals (both saves against Redux's cards) | 112 bytes each | byte-identical | (not run) |
| 84 stage moments (28 stage cards) | stage 5: 4/14/14, stage 18: 2/2/2 | 80 at 0, 3 at -1, 1 at +2 (every card's finish passes identical to inphase2's) | (not run) |
| P9 tree-actual input edges (58) | UP in 6346, a pass early (p9drift1) | 57 (6502 edge a pass late) | 57 |
| Clozer walk input edges 8000-8200 (3) | (not measured off) | 3 | (not run) |
| A2 `Game_work` 1-5300 | every card from 82 | Cardon, Lake equal; Main Gate 5088; Clozer from 5067 (finish 11) | Cardon, Lake, Clozer equal; Main Gate 5088 (inphase1) |
| A4 every state line from 5300 | Cardon `txt` 7556, Lake x 8078, Clozer 8156 | Cardon 802/802, Lake 974/974, Clozer 662/662 equal outside `rand_calls`; Clozer `rand_calls` from 5354 | Clozer 662/662 in every field |
| `make pc-frame` (off) / `frame_run.py --cd-timing cpu` | 13 moments: 8 match, 5 acknowledged (since r9rule1) | **13 of 13 match** | (not run) |
| `make pc-ramhash` (off) / `ramhash_run.py --cd-timing cpu` | PASS 6 of 6 | PASS 6 of 6 | (not run) |
| `make pc-vram` (off) | 104 scenes: 68 match, 36 acknowledged, 0 unexpected | (not a `pc_game` run with the setting) | |

**Cost of flipping the default** (final, m7-inphase3): one line in `src/pc/game/pc_main.c` (the `--cd-timing` default), nothing for a player.
Re-acknowledgements: `make pc-frame` only: with the switch on all 13 moments match (door-a and door-b too, since r9rule1's R9 fix on
master), so all five entries of `config/pc_frame_acknowledged.yaml` (load-first-slip, door-pre, door-a, door-b, door-end, every one a timing
acknowledgement) are removed and nothing new is acknowledged; this replaces cdlag4's estimate above (door-a/b no longer need a renderer study). `make pc-ramhash`, `make pc-vram`, `make pc-test`, the functests and `pc_cdtest`: none (the functests keep the
hooks off; the switch's own tests are in `pc_cdtest` and `pc_gtetest`). Stale documentation: the figures measured with the switch off (the Jev
cross-check windows, stagepic1's lags, p9drift1's off figures). If Redux's vblank period were chosen as well: S, about 15 lines (a carried
fraction of 820 tenths of a cycle a vblank in `clock.c`, the constant in `cpu_time.h`, the switch's tests), no further re-acknowledgement known.

**For the user's decision** (the default and the vblank period). With `--cd-timing cpu` the PC follows Redux pass for pass over cdlag2's whole
script up to the known jingle end (every compared field, all but `cd`, at every pass 4100-6481; `cd` itself differs at 6137, finish 24,
and 6481, finish 25 at the jingle end), the two save seals are byte-identical, 80 of 84 stage moments land on
Redux's pass, Cardon's and Lake's walks are equal in every field and Clozer's in every field but the `rand()` count; with it off the same script
differs from pass 4120. Flipping the default costs one line plus deleting the five `pc-frame`
acknowledgements (all 13 moments then match). Of the four edges left, two (finish 24 and Clozer's `rand()` count, with Clozer's finish 11) close
only with Redux's 149.978-tick vblank, which psx-spx contradicts (150.43); the other two (the tree route's 6502 edge, Main Gate's 5088) need the
larger play-phase model or more study, whatever the vblank. The coder's recommendation: flip the default to `cpu`, and take the vblank period as a
separate fidelity call.

**The default since 2026-11-11** (m7-cdflip1 r1; the user's decision of 2026-11-11 11:25, `docs/lane-rules-route.md` [R4]). `pc_game` runs with `--cd-timing cpu`
unless told otherwise (`src/pc/game/pc_main.c` enables the CPU-time model and hides the Seek bit before it reads its options); `--cd-timing off`
gives the pre-2026-11-11 run for comparisons (it prints `pc_game: cd timing: off (...)`) and replays it byte for byte (the area-3 route's
state log, 10,310 passes, identical to the old default's; the new default's identical to the old `--cd-timing cpu`'s). The model itself stays off
until enabled, so the function tests, `pc_cdtest` and `pc_gtetest` are unchanged (only `pc_game` links `pc_main.c`). The vblank period stays
**150 ticks** (60 Hz, "Clock and pad"). What moved:

| check | before (default `off`) | after (default `cpu`) |
|---|---|---|
| `make pc-frame` | 13 moments: 8 match, 5 acknowledged (load-first-slip, door-pre, door-a, door-b, door-end; all class timing) | **13 match, 0 acknowledged**; `config/pc_frame_acknowledged.yaml` is empty (`frame_run.py --cd-timing off` needs the five back: the file before m7-cdflip1) |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 (5 `timing`-class words still masked) |
| `make pc-vram` | 104 scenes: 68 match, 36 acknowledged | not a `pc_game` run (`pc_gpusoft`): unchanged by construction |
| `pc_cdtest`, `pc_gtetest`, function tests | PASS | the same binaries (no `pc_main.c`): unchanged; `pc_cdtest` 35,341 checks, `pc_gtetest` 807 |
| tool tests (`test_jev_play`, `test_pc_frame`, `test_pc_ramhash`, `test_redux_ramhash`, `test_ramhash_compare`) | pass | 912 passed, 6 skipped (help texts and one comment only) |
| lane6's 15 New Game press routes (`config/pc_play_*.press`, pass moments) | their documented end states | **every one leaves its route at pass 1680** (`death` at 1500): the first fight, where the scripts' headers already say Redux stops following them (`rand()`); the PC now behaves as Redux does there. They replay as made with `--cd-timing off` |
| `config/pc_play_death.press` | hp 0 at 2190, GAME OVER (gmode 9) at 2440 | hp 0 at 2340, no GAME OVER by pass 5000 (no second hit at hp 0) |
| `config/pc_play_savepoint*.press` (`cd:N+K` moments) | three saves, `savesum_check` 3 ok | on the documented card (made with `off`): all presses go down, 3 saves ok, the same end state (`rand_calls` 5,826 against 5,827); the card's generator (`pc_play_citygate.press --save-at pass:26560`) needs `--cd-timing off` |

**Main Gate's pass 5088, closed** (m7-inphase4 r1). A Redux trace of Main Gate's card over 5030-5100 (`-interpreter`, Exec breakpoints on
`CdControlB`, the ring callback, `Cd_state_read_chunks`'s entry and the slot release at its `next:` label, `Cd_supervise` and the loop's wake, each with
`PCSX.getCPUCycles()`) against the PC's (gdb on `pc_game`, the drive model's clock) gives the cause. Redux takes the sound slot's record header
(ring slot 9, type 5: `D_800C1CC8[4].id`/`.w4`, +0x1DA..+0x1DF) in pass 5087 and the bank's head (`SsVabOpenHeadSticky`, `.v` at +0x1D8) in
5088; the PC took both in 5088. The PC ran one sector behind from the stream's start at 5044: Redux enters `Cd_state_read_chunks` 3.3 ticks after the
loop's wake and its ring loop spends real time on each sector (the copy of a whole sector by `func_800176DC` is 3,725 cycles, a sector of a
bank's body sent to the SPU 6,638), so a sector that the drive delivers while the loop works is taken in the same pass; on the PC the loop cost
nothing, and the sector that arrived 2-3 ticks after the loop's entry waited a pass. Redux's per-sector costs (cycles, the loop's turn
included): sector copy 3,725 (41 of 55 turns; 14 at 3,784), bank body 6,638 (82 of 110; 26 at 6,697), a
`LoadImage` block about 969, record headers 300-900, the bank's head open about 16,689; a ring interrupt inside the loop adds 1,900-4,000.

The fix charges the two that dominate, at `PC_HOOK` sites in the FUNCTIONAL `Cd_state_read_chunks`'s ring loop, behind the CPU-time model
(`PC_CPU_SECTOR_COPY_DECICYCLES` 37250 and `PC_CPU_VAB_BODY_DECICYCLES` 66380 in `src/pc/runtime/cpu_time.h`; `pc_cpu_time_charge` advances
whole ticks, so a sector that arrives during the charge is in the ring when the loop looks again, as on the PS1). PS1 code is unchanged
(`make check`). Over 5030-5100 the passes whose consumed ring slots differ from Redux's fall from 46 of 65 to 5 of 65: 5069/5070 and
5078/5079 are one-sector early catches on the PC that re-converge a pass later (the PC's sectors still come 1-3 ticks earlier against the
loop's entry: its `ReadN` is issued at the wake, Redux's 3.6 ticks later, plus the vblank period's drift), and 5100 is the window's edge;
no state field shows them. The other costs (headers, `LoadImage`, the head open) are not charged: no compared field needs them.

Every earlier row re-checked with the fix (the default `cpu`; "before" is m7-inphase3's final run of the same inputs):

| item | before (inphase3 / cdflip1) | with the fix |
|---|---|---|
| A2 `Game_work` 1-5300 (ahead1's four cards against Redux) | Cardon, Lake equal; Main Gate 5088; Clozer from 5067 (finish 11, the vblank period) | Cardon, Lake equal; **Main Gate equal at all 5,300 passes**; Clozer from 5067 (unchanged) |
| CD finishes 1-25, cdlag2's script (step 1 to 12000) | 1-23 equal; 24 in 6136 | the same: the state log is byte-identical (12,002 lines) |
| strict cross-check, every pass 4100-6481, all fields but `cd` | SAME to 6481; `cd` at 6137 and 6481 | the same: SAME to 6481 (the tool's first difference is 6482, the end pass, Redux's state there empty, as before); the PC's log byte-identical to inphase3's, off's too |
| P9 tree-actual route 4990-6880 (consumed mask every pass, 58 edges) | 57 of 58; 1,869 of 1,870 passes (6502) | the same (the per-pass file is byte-identical) |
| A4 every state line from 5300 | Cardon 802/802, Lake 974/974, Clozer 662/662 outside `rand_calls` (from 5354) | the same |
| 84 stage moments (28 stage cards, 10,000 passes each) | 80 at 0, 3 at -1, 1 at +2 | 27 cards' state logs byte-identical; stage 29's differs at one pass: its finish 14 at 6989, Redux's pass (was 6990); every other field equal at all 10,000 passes |
| `make pc-frame` | 13 of 13 match, 0 acknowledged | 13 of 13 match, 0 acknowledged |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 |
| `--cd-timing off`: `frame_run.py` with the five acknowledgements before m7-cdflip1; Main Gate's A2 watch | 8 match, 5 acknowledged | 8 match, 5 acknowledged; Main Gate's watch byte-identical before and after (the hooks charge only under the model) |

**Acknowledged deviations of the default** (until a real-console measurement exists):
- **The vblank period**: 150 ticks against Redux's 149.978 (564,398 cycles) and psx-spx's 150.43 (59.826 Hz); the three disagree, and the user kept 150.
  S20 stretches the Redux R4a comparison reference by 564,480/564,398 (R-Q5 option 4, 2026-11-29).
  [S20 cadence correction](../sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).
  Its edges: Clozer's CD finish 11 one pass early (PC 5065 against 5066, `Game_work` from 5067; "Clozer's finish 11" above), Clozer's
  `rand_calls` from pass 5354, and finish 24 of cdlag2's script one pass early (6136 against 6137, `cd` 24 against 23 at 6137; "Finish 24"
  above; acknowledged by "Orchestrator 2026-11-11 12:25", `docs/lane-rules-route.md` [R4]). A scratch 149.978-tick vblank closes all three (inphase1, inphase3; not landed).
- **The Seek bit**: the default follows **Redux** (no Seek bit; a read shows Read from its first response, as Redux's status reads), not psx-spx,
  whose "only ONE of these bits can be set at a time" gives Seek during a read's implicit seek. The drive model keeps psx-spx's bit
  (`pc_cd_set_seek_bit`, `docs/pc-cd.md`); `--cd-timing off` shows it. So the 2026-10-07 "kept on purpose" ruling of "Same-moment frames" now
  holds only for `--cd-timing off`, and the psx-spx-first rule has one more acknowledged Redux-side choice, the user's.
- **A2 pass 82, the CD edge** (m7-inphase6): `Game_work` +0x1B8/+0x1B9 change one pass early (81 against Redux's 82) on all four of ahead1's cards, since
  `VSync(1)` charges its 65 measured cycles: the drive's sectors fall on whole ticks on the PC, and BASE matched that pass only by a 38-cycle margin
  (Redux's is 2.6 ticks). Acknowledged by "Orchestrator 2026-11-11 17:00" (`docs/lane-rules-route.md` [R4]) until the drive's time is fractional (sized M in
  m7-inphase5, not scheduled before 1.0); "VSync(1) and the loop head's library calls" below.
- Not a deviation of the default, but the open edge with it on: the tree route's input edge at 6502 (chain phase): "The last edges with the
  switch on" above. Main Gate's pass 5088 was the other one until m7-inphase4 closed it ("Main Gate's pass 5088, closed").

**VSync(1) and the loop head's library calls** (m7-inphase5 measured, m7-inphase6 r1 landed; `docs/pc-p9.md`, "Scene 2's press under cpu"
and "Scene 2 in the gate"). Under the switch a `VSync(1)` charged a whole tick (A4), 21 calls a play pass, 20.3 of the 32.4 ticks by which
the PC's play pass outran Redux's in scene 2; from pass 6020 its top no longer waited, and the press was read a pass late. Redux measures
(`-interpreter`, from the call's `jal` to its return, scene 2's card, every call the same in passes 40-140 and 5995-6025; `VSync(1)`
over 14,721 calls in 5500-6200, 57 from entry plus 8 for the call):

| call (model on) | cycles | constant (`src/pc/runtime/cpu_time.h`) |
|---|---|---|
| `VSync(1)` (instead of its tick) | 65 | `PC_CPU_VSYNC_POLL_DECICYCLES` |
| `DrawSync(0)` / `DrawSync(1)` | 231 / 131 | `PC_CPU_DRAWSYNC0_DECICYCLES` / `PC_CPU_DRAWSYNC1_DECICYCLES` |
| `ResetGraph(1)` (other modes unmeasured: none) | 231 | `PC_CPU_RESETGRAPH1_DECICYCLES` |
| `PutDispEnv` / `PutDrawEnv` | 701 / 1,248 | `PC_CPU_PUTDISPENV_DECICYCLES` / `PC_CPU_PUTDRAWENV_DECICYCLES` |
| `DrawOTag` (the call; the transfer runs on its own) | 424 | `PC_CPU_DRAWOTAG_DECICYCLES` |
| `ClearOTagR(ot, n)` (fit through n 8 / 0x200 / 0x1000: 277 / 714 / 4,339) | 238 + n | `PC_CPU_CLEAROTAGR_BASE_DECICYCLES`, `..._ENTRY_DECICYCLES` |

With the model off nothing changes (`VSync(1)` a tick, the calls free; `pc_cdtest` checks both). Re-measured on the merged tree (BASE
`4af51873f` against the charge): scene 2's trace 1,114 passes differ (from 6021) → **0 of 7,134**; `make pc-frame` 17 of 17 → **18 of 18**
(`scene2-flutter`, `cd:24+19`, added); A2 Cardon, Lake and Main Gate 0 → 1 (pass 82, acknowledged above), Clozer 234 → 235; the tree route's
57 of 58 edges, cdlag2's 12,000-pass log (CD finishes 1-37), the strict cross-check and lane1's Lake waves log byte-identical; `make pc-ramhash`
PASS 6 of 6 both; `make release-check` 93 of 94 (`seg_lake_waves` fails the same way on BASE, so it is not moved by the charge).

Tests: `tests/test_redux_ramhash.py` (the Lua hash against Python, the log, the runner with Redux mocked, output confinement, the
determinism failure, the line mode: the lines log, `--no-lines`, run-to-run line differences; hard-linked outputs, the all-or-nothing writer under write/fsync/rename failures,
stale results removed by a failing rerun and by a failed publication), `tests/test_ramhash_compare.py` (the list, the window rule, the verdicts, the line files' coverage, the report's
safety and its full symbol lists) and `tests/test_pc_ramhash.py` (the C writer's files against the
Python reference, the runner's exit codes with a stand-in program, and the real `pc_game` on the synthetic images: a whole-sector-truncated image (in the EXE, in the
root directory, in the volume descriptor), an extent past the end and a negative one each end in `pc_game: setup error: ...`, exit 2 (and `game_run.py` says exit 2, not
1), as do a 256-character `--ramhash` base name, a temporary name that is a link and a checkpoint-0 write that fails (a file size limit)); the C side is in `pc_cdtest`
(`src/pc/cdtest/exetest.c`: the loader, the bss choice, the disc-span errors incl. a file that shrank after it was opened, and the writer, whose open fails for an
unwritable directory, a link or hard-linked temporary file, a too-long name and a non-directory parent, and whose later checkpoint fails as a runtime `-1`); synthetic data only.


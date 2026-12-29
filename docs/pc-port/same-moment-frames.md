## Same-moment frames

M7 task 17. The vblank number is not "the same game frame" (the two time bases differ, "Boot-rung RAM comparison", Timing), so a picture of the PC's display area is
compared with Redux's at the same **game moment**: a point named by events both sides see, never by a vblank count. Both sides draw with a software GPU
(`gpu_soft`, Redux `-softgpu`), so an equal moment should give equal pixels. `make pc-frame` compares and says where it does not.

**The moment.** The two events are the game's own hooks: the top of a pass of the frame loop (`PC_HOOK(frame)` on the PC; on Redux the same instruction, `Game_run_frame_loop + 0x58`,
checked against the built EXE: `lbu $v1, 0($s2)` after the `addiu $s1` that ends the set-up) and an entry of `Cd_request_finish` (`PC_HOOK(checkpoint)`; an Exec breakpoint on
Redux). A moment is `pass:P` (the P-th arrival at the loop top, 1-based, counted from the entry of `main`) or `cd:N+K` (the K-th loop top after the N-th entry of
`Cd_request_finish`, K >= 1). The frame is read at the loop top, i.e. what the display shows when the pass starts. `config/pc_frame_moments.yaml` lists the moments (name, spec, one line).

**Card moments (m7-cardframe1).** A moment past the first fight is out of reach of a few presses from power-on, so the list may name a card:
`card: NAME` takes the moment after Continue from card 1, in runs of its own on both sides, from the same card bytes. The `cards:` entry
NAME is a committed press file played from power-on and a save at one `pass:P` (optionally forged with `stage`/`entry`/`pos`/`car`, the last the stage and area the saved support car is parked in, under the
`cd_timing` the press file was recorded with); `tools/pc/frame_card.py` makes it with pc_game's own card generator and caches it under
`build/pc/frame/cards/`, keyed by the program, the press file and the arguments. The making is deterministic: the boss card and the
area-4 card come out byte for byte as m7-p9pics1 and m7-gpunear1 made them. Redux gets a fresh copy in slot 1 per boot, the PC the file
as a scratch card; `redux.json` records each card's SHA-256, and a changed card asks for a new reference. The cards are game output and
never committed (`docs/commands.md`, `make pc-frame`). `ruin-boss` and `island-top` (m7-cardframe4, with the Kattelox route's `cpu` recording) are made under `cpu`, the game's default; `town`
(`town-scene2`) stays `off`, since its route was recorded under `off` and stalls under `cpu` (m7-cardframe3, `docs/pc-p9.md`, "Cards under cpu").

*Which anchor.* A pass number is the same game moment only if the passes are in step, and they are not: the PC reaches each `Cd_request_finish` a constant number of passes
after Redux ("Boot-rung RAM comparison", Timing: the game's CPU time between callbacks is not modelled). Measured at the four shipped moments: the PC's pass is the Redux pass **+2** every time (`cd:7+3` 207 against 205, `cd:7+300` 504 against 502, `cd:7+900` 1,104 against 1,102, `cd:9+300` 3,719 against 3,717), so the offset does not grow. The intro's animation follows the CD event (the story scene starts
when the chunk is loaded), so `cd:N+K` is the anchor the list uses; `pass:P` stays in the grammar for the moments before any CD request completes and for diagnostics. Pictures
taken at `pass:P` on both sides differ by an animation phase (`pass:400`: 6,926 px) where `cd:7+K` at the same K matches (`cd:7+300`: 0).

*The state check.* The two sides print the game's state at the moment and `frame_run.py` compares it before the pixels: `Game_stage`, the display buffer index (scratchpad byte 0) and
address (`D_80098934`), the window word at `0x80100000` (once either side holds a chunk id, a small non-zero number; while neither does it is what the memory held before, and is
not compared: the rule of `ramhash_compare.py`), the display state the game commanded through the GP1 port (display off from GP1(03h), start from GP1(05h), mode bits 0-6 from
GP1(08h); the probe watches the port, the PC reads `gpu_soft_display()`), and the pass counter (scratchpad u16 at 2) minus the pass number, which is the same on both sides (the
counter is `pass - 1`). A difference there is `DIFF <name>: the game states differ, not the same moment`, never acknowledged.

**Redux side.** `tools/pc/redux_frame.py` boots the disc with `redux/boot_smoke.lua` under `MML_SMOKE_NO_INPUT=1` (headless, `-no-ui -interpreter -softgpu`, no pad input at
all: the attract sequence plays as it plays; the smoke's state deadlines are off, the probe ends the run through `MML_SMOKE.finish`, the runner's wall-clock timeout, 600 s a run,
is the only other end) and loads `redux/frame_probe.lua` through `MML_SMOKE_PROBE`. The probe is passive: Exec breakpoints at `main`, the loop top and `Cd_request_finish`
(addresses from the ELF), a Write breakpoint on the GP1 port (it decodes the `sw` that stored, and keeps the display state), and at a moment `PCSX.GPU.takeScreenShot()`, which reads
the live VRAM at the display position with the size GP1 set. The 1555 data becomes 8-bit RGB as `src/pc/gpu/display.c` makes it, `(c << 3) | (c >> 2)` per channel, the mask
bit ignored, a display commanded off is black. Two runs (default and minimum: `--runs 1` is a setup error) must agree byte for byte, else FAIL; `redux.json` records `runs` and `run_to_run_identical`, and `frame_run.py` refuses a file that says fewer than two or not identical (rerun with `make pc-frame REDUX=1`). Output `build/pc/frame/redux.json` (schema 1: Redux commit, ELF SHA-1, per
moment the state words, the display area and the SHA-1 of its RGB) and `redux/<name>.png`, written through temporary files, fsync and rename; everything under `build/`, no
symlinks (every existing component of an output path from `build/` itself down is checked with lstat before anything is resolved, in both runners; `tools/pc/buildpath.py`, the one rule behind every runner's and wrapper's `under_build`: `redux_otmap`, `redux_ramhash`, `redux_frame`, `redux_libgpu`, `redux_libcd`, `redux_libsnd`, `redux_fncov`, `redux_vram`, `redux_gtemat`, `cd_check` and what imports it; each runner's `main` first collects every path it will write (derived directories and the files already in them, final logs and JSON, `--log`, the scratch parent: `buildpath.Preflight`, `cd_check.preflight` in the wrappers) and judges them all before the first directory is created, file written or subprocess started; final files are written without following a link, the open descriptor checked: `buildpath.write_output_file`), no hard links; `nice -n 10`, own process group.

**PC side.** `pc_game --dump-at MOMENT FILE` (repeatable; FILE under `build/`, validated with the `--dump-frame` destinations and the RAM outputs before anything is created) writes
the display area as an 8-bit RGB PNG at that moment and prints `pc_game: dumped moment <spec> (WxH) to <file>: pass=.. cd=.. since=.. vblank=.. stage=.. window=.. buf=..
counter=.. db=.. off=.. sx=.. sy=.. mode=..`; `--exit-after-dumps` ends the run (exit 0, `pc_game: dumps done`) once every dump is written (not with `--window` or `--ramhash`). The moments
come from the pass observer in `src/pc/runtime/hooks.c` (`pc_hooks_set_pass_observer`; `pc_moment_parse`, `pc_moment_met`), called at every loop top after the counters move and
before the frame bound; `pc_hooks_set_frame_limit` restarts the counters. A moment the run ended before is `pc_game: --dump-at SPEC: the run ended at pass N` (exit 1), a run that
stops at a `pc_missing_*` stub before it just ends there. `tools/pc/frame_run.py` runs it under `game_run.py`'s rules and compares per moment:

| result | meaning |
|---|---|
| `MATCH` | the states agree and every pixel is equal |
| `ACK <name>: N px differ, bbox, max channel difference [<class>/<R items>: reason]` | listed in `config/pc_frame_acknowledged.yaml` (class `gpu` with the R items of `docs/pc-redux.md`, "What Redux does", `timing`, `functional`; reason; pixel count; a changed count is a DIFF; a listed moment that now matches prints a `note:`) |
| `DIFF <name>: ...` | an unlisted difference (a diff PNG under `build/pc/frame/diff/`, the Redux picture dimmed, the differing pixels red) |
| `PENDING <name>` | the PC run ended (at a `pc_missing_*` stub) before the moment; green unless `--require-all` |

**What was measured** (a sweep of 57 moments `cd:7+K`, K = 1..1200, and 10 `pass:P`, plus `cd:2+5` and the title). The list ships three intro moments whose frames match and the title logo, which differs by two
proven R9 ties (item 4, acknowledged). The other intro frames were looked at one by one; items 1-3 are why they are not in the list, and **none of them is acknowledged**, because
no cause below is proven for a moment that differs:

1. **Frames before the game's own first `PutDispEnv`** (everything before `cd:7+2`, and `cd:7+1`: 869 px, bbox `166,207-298,227`): Redux shows the picture that was left in VRAM
   before `main` (`now loading...`, 320 wide, start 0,0, set by code that runs before `main`'s first pass: the probe saw the display-mode writes `GP1 08h = 3, 1` with the pass count 0), the PC
   shows black and the 256-wide power-on mode: `pc_game` starts `ROCK_NEO.EXE` directly, where the disc runs `LOGO.EXE` first (the window word holds a LOGO leftover on Redux and zero on the
   PC for the same reason). Not a game difference; the list starts after the game's first display set-up.
2. **Text fades** (`cd:7+80`: 254 px, bbox `38,62-315,207`; `+95`, `+110`, `+125`, `+200`, `+260`, `+290`, `+299`, `+302`, `+305`, `+320`, `+350`, `+500`, `+800`: 734-6,527 px, the rows of the story text at a
   fade): the animation's phase differs by a pass or two. The PC frame at **the Redux pass number** is much closer (`cd:7+80`, Redux pass 282: PC pass 282 differs by 22 px, PC pass 284, the same
   `cd:7+80`, by 254; `cd:7+125`: PC pass 328 by 36 px, the anchor's pass 329 by 927), but not always the same pass (282 for the first, 328 for a Redux pass of 327): the state is time, not pass, driven,
   which is the per-pass CPU time the model leaves out (the m7-timing finding). Moments that do not sit in a fade match (`+3`..`+12`, `+300`, `+301`, `+900`).
3. **The airship** (1-4 pixels in one or two rows at the sprite's edge in nearly every frame with the sprite on screen, max channel difference 16-99; none at `+300`, `+301`, `+900`): the primitive
   that covers the differing pixel is a flat modulated textured quad (`GP0 2Ch`, neutral colour 128) whose edge-on view is 1-2 pixels wide and 6 high with a UV span of 19 by 65 texels: every pixel
   steps over about 20 texels, so a texel off by one is a large colour step. `gpu_soft` samples a texel at the pixel's integer position (psx-spx gives no sub-texel rule, a CHOICE) with the 16.16
   gradient it copied from Redux (R9), which `docs/pc-redux.md` ("What Redux does", R9; "Uncertain") lists as inexact "at ties". That fits, but a replay of this quad through `make pc-vram`'s player (VRAM plus the words) was
   not done, so it is an attribution by geometry, not a proof, and it is **not acknowledged**.
4. **The title logo, `cd:9+300`** (Redux pass 3,717, PC 3,719: the constant 2; 322 px, rows 201-224, max channel difference 156; the state words agree). Every differing pixel lies on
   two primitives of the frame, and both are exact ties of the interpolation. (a) The background is an untextured Gouraud quad (`GP0 38h`, y 162-240) whose green goes from 0 to 255:
   at row 201 it is 255 * 39 / 78 = 127.5 exactly; 127 and 128 fall on different 5-bit steps (15 and 16), so the whole row differs by one step (ours 123, Redux 132 in 8-bit green). The
   other tie rows, 175 and 227 (42.5, 212.5), fall inside one step and cannot differ. (b) The text is a 1:1 modulated textured quad (`GP0 2Ch`, 256 x 24 texels on 256 x 24 pixels):
   u runs 0..255 over 256 pixels, so u = 255/2 at x = 160, the only column with a tie. Redux samples texel 159's column (the pixels equal their left neighbours'), `gpu_soft` texel
   161's; only the two rows whose neighbouring texels differ show it: (160,222) and (160,224). That is the "inexact at ties" residual of R9 that `config/pc_vram_acknowledged.yaml`
   lists scene by scene (`gouraud-quad`, `tex-quad-*`), so it is acknowledged here as class `gpu`, R9, 322 px (not a replay of these two primitives through `make pc-vram`'s player:
   the arithmetic above is the demonstration, and a count that moves is a DIFF). **Task r9rule1:** with R9's exact rule the title logo
   and `menu-new-game` (item 7) MATCH; both acknowledgements are removed. The door moments' pixels were R9 too: `door-pre` 70 → 0 and
   `door-end` 52 → 0 px (every changed PC pixel now equals Redux's; the state words still differ, so they stay class timing with
   px 0); `door-a` against Redux's `door-b` 6,195 → 6,075 and `door-b` against Redux's `door-a` 11,086 → 11,139: these compare
   with another moment's picture, so a renderer pixel that now equals Redux's own can stop equalling the neighbour moment's
   (`door-b`: 64 PC pixels changed, 5 now agree with Redux's `door-a`, 58 no longer do).

5. **The New Game menu, `cd:9+405`, `+450`, `+700`** (reached by pressing START at `cd:9+400` on both sides, "Scripted input"; own moments file, `Game_stage` 0, window `0x14`, buffer, display start and mode
   agree; Redux pass = PC pass - 2 at the CD event, as before): 320 px each, one row, `0,201-319,201`, max channel difference 9, the same row as item 4(a). At `cd:9+450` the GPU input of the
   frame was captured (`pc_game --press cd:9+400 START --dump-gpu-at`, then `redux_gpucap.py --reuse`): gpu_soft's replay reproduces the PC picture, Redux's GPU on the same 15,594 words
   reproduces Redux's own in-game picture, and the two renderers differ by those 320 px on the PC's input. That is what was measured: **the renderer difference on the PC's words reproduces the
   visible residual**. It does not prove that the game's word stream or the VRAM behind it are identical to Redux's (different streams or invisible VRAM contents can render the same picture, and
   no word-for-word comparison was made here: `--redux-words`). The differing row lies on the frame's full-width Gouraud background quad (174 px), a semi-transparent quad (134 px) and 6 textured quads (12 px) drawn over it:
   probably the same interpolation tie as item 4(a), by geometry (width 320, height 78, row 201 = the middle of y 162-240); that attribution is inferred, not replayed through `make pc-vram`'s player. Not in the shipped list or the acknowledged file (the menu moments are in no shipped list); the count is 320 at all three moments.

6. **After the closing ring, `cd:13+10` and `cd:14+200`** (own moments file; the Redux run reaches both, unlike `cd:12+1500`, which `frame_probe.lua` cannot reach because it counts from the last CD event and
   CD 13 comes about 1,485 passes after CD 12): `cd:13+10` (`Game_stage` 7, window `0x1A`) **matches**; `cd:14+200` differs by 322 px, bbox `0,201-319,224`, max channel difference 156, the same
   numbers as item 4, which fits the title logo being on screen again (the picture was not looked at, nor a GPU capture taken), so it is probably the same R9 tie class.

7. **Buffer phase: the New Game menu, the load and the door scene** (M7 task m7-bufphase; the moments `menu-new-game` to `door-end` of the shipped list, with the `press:` list: START at `cd:9+400` and `cd:9+700`).
   The finding of 2026-10-05 (the PC shows the other display buffer at the door scene, `cd:12+940..1010`) is a **phase slip that starts at the 12th `Cd_request_finish`** and is a model difference
   the port keeps on purpose (case b of the task; no runtime code changed).
   *Bisect* (Redux with `redux/frame_probe.lua`'s pass trace, `tools/pc/redux_frametrace.py`, one boot to `cd:12+30`, ~170 s; the PC with `tools/pc/frametrace_pc.py` (gdb with `tools/pc/frametrace_gdb.py`), ~85 s for 4,400 passes). The pass at which the N-th
   `Cd_request_finish` is entered, Redux / PC (the offset): CD 2 43/44 (+1), 3 132/133, 4 175/176, 5 186/187, 6 195/196 (+1), 7 203/205 (+2), 8 3,329/3,331, 9 3,418/3,420, 10 4,229/4,231,
   11 4,253/4,255 (+2), **12 4,258/4,261 (+3)**. The loop flips the buffer every pass (`buf = *sp0 ^ 1`), so equal `cd:N+K` moments show the same buffer exactly while the offset is even:
   `load-last-agree` (`cd:11+5`, Redux pass 4,257 / PC 4,259, buf 0 both) agrees, `load-first-slip` (`cd:12+1`, Redux 4,258 buf 1 / PC 4,261 buf 0; db `0x800c0cd8`/`0x800c0c48`, sy 256/0) is the first moment that differs, and every later
   moment keeps the other buffer (door scene: `cd:12+940` Redux pass 5,197 buf 0 / PC 5,200 buf 1; `+954`, `+955`, `+1010` the same). Pictures: black on both sides at `cd:12+1`; `door-pre` and `door-end` are the same scene (70 and 52 px of animation phase);
   `door-a`/`door-b` are the two halves of the scene's every-pass alternation (corridor shot / dark frame), so the PC's `door-a` is the picture of Redux's `door-b` (6,195 px) and the other way (11,086 px): at one name every pixel differs, 76,800 px.
   *Event between the last agreeing and the first differing moment*: the four commands of the XA stream read (`CdControlB` Setmode 14, Setfilter 13, Setloc 2, ReadS 27) issued by the loader state machine, and then its wait for status bit 0x20.
   Redux issues the four in pass 4,257 and enters `Cd_request_finish` in the same pass (status 0x22 read at once). The PC issues them in the same pass, then runs one more pass (`CdControlB` GetStat 1, GetlocP 17) and enters `Cd_request_finish` a pass
   later (status 0x42, the Seek bit, then 0x22).
   *Counts* (per pass, both sides): 1 `DrawSync(1)`, 2 `DrawSync(0)`, 1 `DrawOTag`, 1 `PutDispEnv` (while `Frame_skip_put_env` is 0) and `VSync(1)` 1-21 times; Redux additionally `VSync(-1)` 45-90 times a pass (the original library's own polling, which the
   HLE does not call), and a few heavy passes (pass 4,253: 16 vblanks, followed by a 0-vblank pass), where every PC pass is exactly 2 vblanks (the virtual clock, "Clock and pad"). Between `cd:11` and `cd:12` Redux takes 22 vblanks in 5 passes,
   the PC 12 vblanks in 6 passes.
   *Cause.* `src/pc/cd/cd_drive.c` follows psx-spx: the first response of ReadN/ReadS after a Setloc carries the Seek bit (0x40) until the first sector, and Read (0x20) only afterwards. Redux never shows Seek (the deviation Q3/Q5 of
   "Measured record", kept on the user's hybrid ruling of 2026-10-02: psx-spx wins where Redux contradicts it). The loader (`Cd_state_read_range`, state 3) polls the status for 0x20, so on the PC it finds it one pass later than on Redux. Tried and
   reverted: giving the first response Redux's status; the offset is then +1 at `cd:2..12` throughout (odd), so all buffer phases would flip, the title-logo included (it agrees today by the +2 of the offset at CD 9). The pass counts
   per CD event are thus a model property, not a bug of one pass: the PC's pass is not the Redux pass, and the state words that differ at these moments are the buffer index, its address and the display start (buf, db, sy) only.
   *Acknowledged* (`config/pc_frame_acknowledged.yaml`, class `timing`): `load-first-slip` (0 px), `door-pre` (70), `door-a`, `door-b` and `door-end` (52); the entry's optional `state: [buf, db, sy]` lists the state words the
   moment may differ in (never the stage, the window word, the display mode or the pass counter; the pixel count is judged as before, and a listed word that now agrees is a note). **`door-a` and `door-b`** are judged by an
   explicit alternate-image reference, `alt:`: the PC's `door-a` is compared with the Redux picture of `door-b` (pinned 6,195 px) and the PC's `door-b` with Redux's `door-a` (pinned 11,086 px); the same-moment state words are still compared
   (and the same-moment pixel count is printed, 76,800, not pinned), so a solid, unrelated or merely same-moment frame is a DIFF (tests: `tests/test_pc_frame.py`, `test_a_solid_or_unrelated_frame_fails_an_alt_moment`). `alt` belongs to class `timing` with `state`;
   its target must be another moment of the list, whose Redux picture is loaded even when `--only` leaves that moment out. `menu-new-game` (`cd:9+500`, 320 px, row 201)
   is class `gpu`, R9, by the geometry of item 5 (not replayed). The other new moments match.
   *Kept on purpose.* The Seek bit stays as psx-spx has it (the user's hybrid rule of 2026-10-02; orchestrator ruling on the bufphase question, 2026-10-07): no runtime change, the phase slip is acknowledged, not fixed.
   *Since 2026-11-11* (m7-cdflip1, the user's decision): `pc_game` hides the bit by default (`--cd-timing cpu`, Redux's status), all 13 moments match and the five
   acknowledgements are gone; the slip above, and its acknowledgements, belong to `--cd-timing off` only ("The default since 2026-11-11").

Result (`make pc-frame`): `pc-frame: 13 moments, 6 match, 7 acknowledged, 0 unexpected, 0 pending (Redux 6a5223a1 -interpreter -softgpu)`; the Redux side (`REDUX=1 make pc-frame`: two boots, 249 s and 202 s, ~8 min with the PC run) now runs
`MML_SMOKE_LIVE_FRAMES=1000000` (the smoke's own 450-frame end of a run would cut off the door scene); ~30 s with `redux.json` kept. The pictures are game output under `build/` and are not committed.

**Buffer phase: rerun.** `tools/pc/redux_frametrace.py --until cd:12+30 --moments FILE` (a moments file with the `press:` list; `MML_SMOKE_LIVE_FRAMES` is set by it) writes `build/pc/bufphase/redux.trace`; the PC's is
`tools/pc/frametrace_pc.py --frames 4400 --moments FILE` (`build/pc/bufphase/pc.trace`, gdb's output beside it as `pc.trace.log`; `--name`, `--out`, `--timeout`, default 600 s). Both print `T <pass> cd=.. since=.. buf=.. counter=.. ..` at each loop top
and `C ..` at each `Cd_request_finish`; the files are game-derived measurements (counts and state words only) and stay under `build/`.
*Evidence rules.* Each trace ends with a completion marker `E lines=L tops=T cds=C pass=P` (the counters of every line before it); `redux_frame.validate_trace` judges a file: the marker is the last line and its counters are the file's own, the `T` lines are the
passes 1, 2, ... in order, each `cd=` is the number of `C` lines before it, and for a Redux trace the stopping moment's pass carries the moment's own `cd` and `since`. `redux_frametrace.py` also parses and validates the probe's log
(`validate_log`: the `end` line, no probe error, every press down once, the moment reached) and exits 1 on a missing, empty, cut-off, error-bearing or short trace, a failed trace write, flush or close in the probe (noted as a probe error, so `end errors=N`),
or a run that wrote no trace. `frametrace_pc.py` runs `gdb -batch -nx` and its program as a process group with a timeout and the project's signal handling (`smoke.kill_group`: SIGTERM, SIGKILL after `--grace`): a stalled run, an interruption (exit 128 + signal)
or a bad exit keeps the partial trace and the log and fails; a pass needs gdb's exit 0 after the program's `pc_game: frames N reached` and a whole trace through pass N.
*Output safety.* Both entry points check their outputs before anything starts (`under_build`, `checked_destination`: under `build/` by spelling, no link on the way or as the final file, an existing file a plain file with one hard link) and publish all or nothing
(`publish_bytes`); an unsafe path is exit 2 with nothing created. `frametrace_gdb.py` has no path of its own: the runner creates the trace as an exclusive file in a private scratch directory and hands gdb the open descriptor (`TRACE_FD`), which the script
`fstat`-checks (regular file, one link) and refuses to start without. Tests: `tests/test_frametrace.py` (the validator, the Redux wrapper with `run_once` mocked, the probe's trace under libluajit incl. a failing write on `/dev/full`, the runner with a fake debugger:
confinement refusals, a stalled inferior, an interruption, the gdb script's refusals under the real gdb).

**Other moments.** `make pc-frame` takes the list from `config/pc_frame_moments.yaml`; `.venv/bin/python tools/pc/redux_frame.py --moments FILE` and `frame_run.py --moments FILE --only NAME`
take another list (the same format) for a sweep; add a moment to the shipped list only when it matches or the difference is explained as above. The airship's 1-6 pixel differences (item 3)
may be the same tie class (the sprite is a 1:1-ish textured quad whose gradient steps over many texels); that is open until a frame is analysed the way item 4 was.

Tests: `tests/test_pc_frame.py` (the grammar, the picture conversions and PNG reader, the probe log and its validation, the runner with Redux mocked, `frame_run.py`'s comparison and CLI with `pc_game`
mocked, the real `pc_game`'s `--dump-at` argument errors, static checks of the probe), the C side in `pc_padtest` (`pc_moment_parse`, `pc_moment_met`, the pass observer, the counters).


## pc_game start-up

What the PS1's BIOS and crt0 do before the game's first function, done by C in `src/pc/game/pc_main.c` (M7 task 10). The program is
`pc_game [--cue FILE | --chd FILE] [--exe-sha1 HEX] [--frames N] [--ramhash FILE [--ramlines FILE] [--checkpoints N] [--margin N]]` (`--frames`: "Idle hook" below).
No arguments, or `--play` with options, loads user config and opens a window; see [Playing on Linux](../playing.md).
The repository disc defaults below apply to developer invocations (flags without `--play`).

1. **The disc.** `--cue` or `--chd` (one only; default `<repository root>/disks/us/MML.cue`, or
   `<repository root>/disks/us/MEGAMAN_LEGENDS.chd` when that CUE is absent; the root baked in at build time (`PC_REPO_ROOT`), or, in the release program
   `build/pc/release/pc_game` that `make dist-linux` ships, the executable's folder found at start-up: no build path is baked in, m7-relpath1;
   [build from your own disc](../building-from-your-disc.md)) is opened read-only through the CD
   layer; `CdInit`, then `pc_cd_iso_read_file` (`src/pc/cd/cd_iso.c`) finds `ROCK_NEO.EXE` through the ISO 9660 walk and reads it with the
   libcd HLE calls the game's own loader uses. `--exe-sha1` (the runner passes `config/disc.us.yaml`'s) is compared with the SHA-1 of what was
   read (`pc_sha1_hex_of`, our FIPS 180-4 code); a mismatch is a setup error. Without `--exe-sha1` the check is skipped (the hand-run case).
2. **The load.** `src/pc/cd/cd_exe.c` (`pc_exe_boot_load`): the PS-X EXE header is parsed (`pc_exe_parse`: magic, text address `+0x18`, size `+0x1C`,
   bss `+0x28/+0x2C`), the text is copied into `ps1ram` at the header's address and the bss range cleared. **The bss range**: from the header
   when it carries one (size nonzero), else from the linked bounds. ROCK_NEO's header has none (`+0x28/+0x2C` are zero: the PS1 clears the range
   in crt0's first loop, `__SN_ENTRY_POINT`, which this program never runs), so the bounds are the two addresses that loop loads, the symbols
   `D_80098158` and `D_800C5688` (`0x80098158-0x800C5688`) of the matching build's ELF, which `tools/pc/gen_syms.py` emits into `build/pc/syms.ld`
   as `pc_main_bss_start` / `pc_main_bss_end` (names and addresses only; a missing symbol pair emits nothing and `pc_game` then fails to link, a
   bad range is a generator error). They are not splat's `main_BSS_END` (`0x800D8800`): that ends the section as laid out and is `0x13178` bytes
   past what crt0 clears. `pc_exe_choose_bss` reports which source was used (`header` / `linked`); an end outside RAM or past the text is a setup error.
3. **The EXE-image check** (H.3, `pc_exe_verify`): after the load, every byte of the text range outside the bss range equals the file's own, and the
   bss range is zero; a mismatch is `ps1_fatal` (a bug in the loader or a stray write, never a data problem). It is part of start-up and covered by
   `pc_cdtest` (`src/pc/cdtest/exetest.c`: corrupting one byte inside and outside the bss range, at the range's edge, is caught with its address).
4. **The rest.** `pc_hooks_set_frame_limit` (with `--frames`), `pc_r4_install`, `pc_kernel_init`, `pc_clock_reset`, checkpoint 0 (with `--ramhash`), then `Game_run_frame_loop()`.

**Sharing with `make pc-cd`.** `pc_cdcheck` (`src/pc/cdcheck/`) now calls the same `pc_cd_iso_read_file`, `pc_sha1_hex_of` and `pc_exe_parse`
instead of its own copies; what stays in it are its checks (the LBA from `disc.xml`, the two symbols against bytes the wrapper derives, the negative
runs). `src/pc/runtime/outpath.c` (`pc_out_confine_dir`, `pc_out_join`, `pc_out_open`) is the output confinement `pc_xacheck` had, moved and given
the root as an argument: under `<root>/build`, plain directories, `O_NOFOLLOW`, one hard link; `pc_xacheck`, `pc_game --ramhash` and the tests use it.

**Exit status** (`tools/pc/game_run.py` classifies it; `make pc-game`): the program exits **2** with one `pc_game: setup error: ...` line for anything that
stops it starting (usage, no or unreadable disc image, a disc image too short for its volume descriptor, root directory or the EXE or an extent past its end (checked by `check_span` in `cd_iso.c` before each read, so it is a message and not the drive model's fatal), another EXE than `--exe-sha1`, a malformed EXE, an unusable `--ramhash` path (checked when it is opened: the name, the confinement, the result's `lstat`, the temporary file created and removed again), a failure writing checkpoint 0). A failure at a later checkpoint, or a read the drive model cannot deliver while the game runs, stays a runtime failure (an abort, `ps1: ...`): `game_run.py` prints
`pc-game: setup error: ...` and exits 2 (not a FAIL of the game). A runner with no image at all says `pc-game: skipped: the disc image ... does not exist`
and exits 2 before running anything. Exit 0 is a normal end (a `--ramhash` run that reached its stop rule); an abort whose only text is one
`pc_missing_*` stop line (and that stub's `thread:`/`from:` lines) is the expected stop; any other abort, signal, status or a hang past `--timeout` is
`pc-game: FAIL (...)`, exit 1.

**`PC_HOOK`.** `include/version.h`: on the PS1 `PC_HOOK(...)` is empty; under `VERSION_PC` `PC_HOOK(name, args...)` is `pc_hook_<name>(args)` (declared in
`include/pc_hooks.h`; the arguments are not evaluated on the PS1). The uses today are `PC_HOOK(checkpoint);` at the top of `Cd_request_finish` (`src/main/cd_loader.c`), after the
declarations (the compiler is C89), and `PC_HOOK(frame);` / `PC_HOOK(idle, Frame_vsync_count[0] < lim);` in `Game_run_frame_loop`'s frame loop (next section). `src/pc/runtime/hooks.c` defines `pc_hook_checkpoint()` (calls the handler `pc_hooks_set_checkpoint` installed, none
by default), so any program linking `libgame.a` resolves it. `make check` is byte-identical with the hook (the macro is empty there); that is the proof.

**`PC_HOOK(sound_request, cmd)`** (`Game_over_state` step 2, `src/main/game_states.c`): the sound request with the command alone. The original calls `func_8001A008` with the command in a0 and nothing else (a1/a2 are what `Cd_wait_idle`'s frames left), and a prototyped C call cannot be written. `PC_HOOK(...)` is empty on the PS1 and cannot stand in for the call, so the site is an `#ifdef VERSION_PC` / `#else` pair whose PC arm is only the hook; the PS1 arm is the call through an unprototyped function type, which keeps the original's instruction stream (`make check` and `diff.py` prove it). Chosen over a general `PC_HOOK_ELSE(name, ps1_stmt, ...)` form: there is one such site, and a statement-level macro that selects the PS1 statement would be a second, unrestricted way to write different game behavior per build (the objection to the earlier `PS1_OR_PC`, which is gone). `pc_hook_sound_request(cmd)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed call `func_8001A008(cmd, 0, 0)`. `hooks.c` lives in `libpcrt.a`, which the programs without the game link too, so its reference to `func_8001A008` is weak (the hook is only called from game code, which defines it). Why 0 and 0, for this command: the consumer of command 0x41 (kind 1 in `Sound_command_records`, `Sound_command_start_sep`) reads the queued word +4 only for being nonzero (nonzero skips the shortcut for a slot already playing the command) and never the word +8, so the zeros take the ordinary path and nothing else is selected. Other callers do pass nonzero payloads for their own commands (`collide_moji_hud.c`: `(0x81, 1, 0)` at line 4646, `(0x84, 0, 0x64)` at line 4220); this is not a convention of the sound request. `src/pc/functest/Game_over_state.c` checks the queued record (byte 0 = 0, +2 = 0x41, words +4/+8 = 0) through the production `func_8001A008`.

**`PC_HOOK(marker_make, ...)`** (st19 `func_80106CF4`, two sites, `src/ovl/st19/near_actors_and_gun_foes.c`; acknowledged deviation, m7-headers10 r2): the PS1 code calls `Stg_particle_emitter_spawn_warmed` (`func_8010E99C`) (six parameters, `awards_and_effects.c`) with five arguments; the sixth, `flag` (bit 0x20 of the made object's byte +6 is set or cleared by it), is the callee's read of the caller's outgoing-argument word at sp+0x14, which `func_80106CF4` (frame 0x38, fifth argument at sp+0x10) never writes: old stack content, no constant value. Each site is an `#ifdef VERSION_PC` / `#else` pair like `sound_request`: the PS1 arm is the call through the five-parameter `MakeMarkerFn5` cast (the original's instruction stream), the PC arm is the hook alone. `pc_hook_marker_make(pos, a, b, n, w)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed six-argument call through the R4 lookup (`PS1_FN`, address `ST19_MARKER_MAKE_FN` in `include/memmap.h`) with **flag 0**. The 0 is the project's native residue policy (`PS1_RESIDUE`), **not** a proven PS1 value: reproducing the PS1's stale byte would need runtime evidence or a modelled PS1 stack. Effect of the choice: the made marker object's bit 0x20 of byte +6 is cleared.

**`PC_HOOK(model_chain_no_head, head)`** (`Model_draw_entry_mode0`, `Model_draw_entry_mode2`, `Model_draw_entry_mode3`, two sites each, `src/main/world_draw.c`; m7-fablepass9): a chained face (flag bit 28) links right after the last head primitive, whose address the loop keeps in a word that starts as 1. The PS1 code has no test for a chained face that comes before any head face: it would link through address 1, or hand slot 1 to `Model_split_quad` (an address error the game's data never causes). The hook returns nonzero for that start value and the PC build skips the face's link or its split; the functests' head-one cases pin the skip. The PS1 build has no code at the two sites.

**`PC_HOOK(st06_ray_hit, ...)`** (st06 `func_801180F8`, two sites, `src/ovl/st06/flyers_and_routes.c`; m7-sweep100 r3): the PS1 code calls `func_80118708` with the stage record and the player record, but the callee takes the stage record alone and never reads the second argument (the other callers pass one). The unprototyped declaration (`()`, `include/ovl/st06_decls.h`) keeps the original two-argument call on the PS1 side (a prototype changed `func_801177D0` and `func_8011837C` and overflowed the payload: `docs/hard/hard-m7-sweep100.md`); the PC side, through the `RAY_HIT` macro (`#ifdef VERSION_PC`), makes the typed one-argument call: `pc_hook_st06_ray_hit(rec)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) through the R4 lookup (`ST06_RAY_HIT_FN` in `include/memmap.h`). No value is lost, so this is not a residue choice.

**`PC_HOOK(hit_queue, ...)`** (st03 `func_80111F98`, r2): `Hit_queue_test` takes four arguments, the PS1 caller passes three (`val` is a stale `a3`). PC arm: `pc_hook_hit_queue` passes val **0** (`PS1_RESIDUE` policy, not a PS1 value). Test `st03_func_80111F98.c`.

**`matrix_trans_zero`: measured** (M7 stage 6, task `mulwatch`; a one-off probe, not a repo tool). `PC_HOOK(matrix_trans_zero, &mul)` in st00 `func_80112D14` (`src/ovl/st00/stage_entry_and_intro_cues.c`) zeroes the three
translation words of the local `mul` that `MulMatrix0` leaves alone, so the copy to record+0x2C/0x30/0x34 stores a defined value on the PC (stack contents on the PS1). Question: does anything read those words?
Method: the boot smoke (`redux/boot_smoke.lua`, title, New Game menu, first stage, then 16,000 live frames with no input: 18,368 vsyncs from boot) in PCSX-Redux (`-interpreter`, BIOS SCPH-7001
(US), `Scph7001.bin`) with a passive Lua probe loaded through `MML_SMOKE_PROBE` (kept in the session scratchpad, not in the repository): an Exec breakpoint on `func_80112D14`'s entry (address from
`build/us/ovl/st00.elf`, counted only while the window word `0x80100000` is st00's `0x13`), and on each record seen (`a0`) one Read and one Write breakpoint over its bytes 0x2C..0x37; each access decoded
from the instruction at `pc` (load/store opcode and `rs + imm` inside the range), the last store to each word kept per record, the record's byte 9 (`f09`, what `func_80113010` dispatches on) read at each load. Controls:
Exec counts on the dispatcher `func_80113010` (4,731 entries, f09 0x00 x3,412, 0x01 x91, 0x02 x620, 0x03 x608) and the handlers; the stores of `func_80112D14` itself were seen 91 times per word, one per call.
Of the 4,781 watched accesses 3,005 had both `pc` and `pc - 4` as matching instructions (the later was taken); the 894 loads and 882 stores with only one candidate were all at `pc`, and the three load sites
below have equal counts, so the attribution holds. Result (a third run asked for 40,000 live frames died part-way with a Redux `Lua Breakpoint invoker threw an exception`, no final dump, its last interim dump has the same counts; the 12,000 and 16,000-frame runs finished clean, `end errors=0`): `func_80112D14` ran 91 times on 2 distinct records (vsyncs 6,167..6,345, 90 of them on one record), and the words were loaded from **three sites only, all in main's `Model_draw_placed`** (`+0x178`, `+0x17c`, `+0x180`: `lw` of block+0x18/0x1C/0x20 = record+0x2C/0x30/0x34, a 16-byte block copy
into the stack local at `sp+0x38..0x47`), once per word per drawn frame:

| site (per word) | loads | value read |
|---|---|---|
| `Model_draw_placed+0x178/0x17c/0x180` | 90 per word, record f09 = 1 | last store `func_80112D14+0xb8/0xc4/0xd0`: the `MulMatrix0` translation words (stack contents on the PS1) |
| same | 620 per word, record f09 = 2 | the same stores (`func_80112E80` and the library's `MulMatrix0` write none of the three words) |
| same | 184 per word, record f09 = 3 | last store `func_80112F70+0x40/0x44/0x48`: another writer's value |

No load from any other pc (no st00 handler, no `StgMove` reader, no library code, not `func_80112D14` itself), none of a value no one had stored. Static check of `Model_draw_placed`'s asm: `sp+0x3C/0x40/0x44` are only
stored (the copy), never loaded, and no pointer into that range is formed (the `sp`-based pointers are at 0x10, 0x20, 0x28, 0x2A, 0x2C with reads to 0x39, and 0x48/0x50), so the loaded words are dead; the C
`Model_draw_placed` (what the PC runs) has no such copy. Verdict: the hook's assumption holds in the form "no consumer depends on the words" (the earlier static survey missed the load, a dead block copy); the
comment in `text.c` ("Nothing reads them") is not literally true on the PS1 and should say that. Limits: one autonomous run of the first stage's opening, two records; a Read breakpoint matches an access
by its first address.

**Idle hook and frame bound** (M7 task 12). `Game_run_frame_loop`'s frame loop (`src/main/game.c`) starts every pass by waiting until the VSync callback has raised
`Frame_vsync_count` to `scratchpad[1]` (2 at boot: one pass per two vblanks): `do { PC_HOOK(idle, Frame_vsync_count[0] < lim); } while (Frame_vsync_count[0] < lim);`. Nothing in that loop is a
library call, so without the hook the wait reads the same word forever (`make pc-game` was `FAIL (no exit within 20 s: hang)`).
- **The callback** that raises the counter is `Frame_vsync_cb` (installed by `VSyncCallback` in `Game_system_init`, and again by the scheduler's restart path in
  `func_80012C80`): it *adds* 1 to `Frame_vsync_count` and returns it (the design report's D.2 said "decremented"; the C and the PS1 asm say adds, and the loop
  compares with `<`). The libetc HLE hands it to the clock (`pc_clock_set_vblank_fn`), which calls it at each vblank after the counter and the pad refresh.
- **`pc_hook_idle(waiting)`** (`src/pc/runtime/hooks.c`, no handler to install) is `if (waiting) pc_clock_advance(pc_clock_ticks_to_vblank())`, `waiting` being the loop's own
  condition, passed as the hook's argument (the smallest form: the loop stays the `do`/`while` with an empty body on the PS1, whose object is unchanged, and the argument is
  not evaluated there because `PC_HOOK(...)` is empty). One call with the wait open is exactly one vblank, from any
  position inside a vblank span (150 ticks); a boundary already due (time moved behind the clock's back) is the one it handles, with no time moved. The vblank's
  CD events due up to it are delivered first, as in the CD layer's own waits. A wait that is already satisfied (the counter at or above `lim`, or `lim` 0) spends no time and runs no callback, as the PS1's empty loop leaves at once. No wall-clock sleep and no SDL (presentation is task 16). With vblank handling off
  (`StopCallback`) the time still reaches the boundary but no callback runs, so a wait on the callback's counter would not end: loud only by the runner's timeout.
- **`PC_HOOK(frame)`** is the first statement of each pass; `pc_hooks_frames_completed()` is the number of calls minus one (the first call starts pass 0). `--frames N`
  (N from 1 to 2^31-1, digits only: `pc_hooks_parse_frames`; anything else is a setup error, exit 2) ends the program with `pc_game: frames N reached` and exit 0 at
  the call that finds N passes completed, so N whole passes ran, the work after the wait included. Counting at the top, not inside the idle hook, because a pass whose
  wait is already satisfied advances no time in the idle hook. `tools/pc/game_run.py` passes `--frames 600` by default (`--frames N`, `--frames 0` for none; an own `--frames`
  after `--` wins), so `make pc-game` ends by itself: `pc-game: exited with status 0 (pc_game: frames 600 reached)`. A `pc_missing_*` stop before that is the same stop as before.
- **Busy waits.** The scan of the C sources and of every still-asm function of main (a label, up to five instructions of loads and ALU work without a call or a store, a
  branch back to it) finds this one spin only (the other hits are loops over a finite range or list); LOGO's `while (Logo_decode_busy != 0)` is not in `pc_game`. The other waits of
  the boot rung are library calls and the kernel yield: `CdSync` and `VSync` move the clock (the CD layer's waits), but `DrawSync` returns synchronously without moving time (the
  software GPU is not asynchronous), and `ChangeTh` switches coroutines without advancing the clock itself; a task that yields returns control to the frame loop, whose idle hook
  then spends the time. `make pc-game` currently stops earlier, at an address-translation abort from `Sound_reverb_preset_address` (`s32 *Sound_reverb_preset_address[]` in `src/main/cd_loader.c` holds a
  host pointer that `Sound_mixer_step` reads back as a PS1 address; a decomp-lane fix, not an idle-hook matter).
- **Test**: `pc_padtest` (it owns the clock): one idle call is one vblank at six offsets in a span, the callback runs once per call and sees the raised counter, a due boundary,
  vblank handling off, the game's wait with `lim` 1..3 ends after exactly `lim` calls, a wait already satisfied (count equal to or above `lim`, `lim` 0, three offsets in a span) spends no time and runs no callback, the frame bound (the call, once; the count; a bound of 1; no bound), `--frames` parsing.

**`--ramhash FILE`** writes the PC side of "Boot-rung RAM comparison": checkpoint 0 at `main` entry, then one per `Cd_request_finish`, the same stop
rule as `redux_ramhash.py` (`--checkpoints N`: 0..N; else the first checkpoint whose word at `PS1_STAGE_WINDOW` (`0x80100000`) is `0x14`, plus
`--margin`, default 1; the program then exits 0). `src/pc/runtime/ramhash.c`: 512 page hashes of `ps1ram`, FNV-1a 32 over little-endian words (the
Python definition's text is compared by the tests), `frame` the virtual clock's vblank count, `state` the fixed value `"PC"` (the comparer does not read
it), `window` and `stage` from `ps1ram` and `Game_stage`. The JSON is written to a uniquely named, exclusively created temporary (`.pcout-XXXXXX` in `FILE`'s directory, `outpath.c`'s `pc_out_tmp_create`, the same calls as the frame dumps; nothing is ever made at `FILE.tmp`, and an existing file of that name is not looked at), `fsync`'d and renamed over `FILE` after every checkpoint (the directory and `FILE` are looked at again before the temporary is made and just before the rename: a link or another file put there since the start is refused), so
a run that aborts later leaves a valid file of the checkpoints it reached (`pc.complete` is false until the stop rule is met; `pc.exe_sha1` and the
selection are recorded). `FILE` must lie under `build/` (the confinement above).
`--ramlines FILE2` (needs `--ramhash`, opened together with it before checkpoint 0, the same confinement; the results `FILE`/`FILE2` must differ, as written and behind the directory's real path: compared before any file is created or removed, so `--ramhash X --ramlines X` is exit 2 with an existing result left intact (`--ramhash X --ramlines X.tmp` is two ordinary names now: the temporaries are not named after the results); a result name starting with `.pcout-` is refused; the same rule covers `--dump-frame` destinations: the one or two result names are compared with every dump destination before this writer or the frame dumps open anything, "Video") is the line mode: at every checkpoint the same
hash of every 64-byte line (64 per page, 32,768 per checkpoint; `pc_ramhash_line`), written the same way (temporary file, `fsync`, rename) as `FILE2`
(schema 1, `kind: "lines"`, `side: "pc"`, `checkpoints[].pages`: 512 strings of 64 x 8 hex digits, about 2 MB per checkpoint). Cost: about 0.3 s for the PC run.

**`make pc-ramhash`** (`tools/pc/ramhash_run.py`): runs `pc_game --ramhash build/pc/ramhash/pc.json` through `game_run.py` (log `build/pc/ramhash/pc_game.log`,
a stale `pc.json` removed first), then `ramhash_compare.py build/pc/ramhash/redux.json build/pc/ramhash/pc.json --common` (the new option cuts both files
to the checkpoints both have). With `redux.lines.json` next to `redux.json` (`redux_ramhash.py` writes it unless `--no-lines`) it also passes
`--ramlines build/pc/ramhash/pc.lines.json` and the comparer `--lines-redux/--lines-pc` and `--report build/pc/ramhash/lines.txt` (every differing page narrowed to
its differing lines, see "Line narrowing" below); without it a note says pages only. Stale `pc.json`, `pc.lines.json` and `lines.txt` are removed first.
 Exit **0**: the run ended normally (a stop line or exit 0) and every checkpoint both sides reached matches; the last line
says `PASS (K of N checkpoints compared, all match)` and the line before it how far the PC got and how it ended. **1**: a compared checkpoint differs, or the
PC run failed (not a stub: another abort, a signal, a hang past the timeout), or it wrote no checkpoint. **2**: setup (no program, no image, no `redux.json`:
the message names `tools/pc/redux_ramhash.py`; a bad output path; the program's own setup error). An early `pc_missing_*` stop is not a failure by itself.

**Checkpoint 0 against Redux** [M] (the run now ends at `ps1: ps1_to_host: address 0x005c91f8 is not in PS1 RAM` in `Sound_mixer_step`, in pass 0 of the frame loop, before any `Cd_request_finish`: `Sound_reverb_preset_address` holds a truncated host pointer (pointer-bearing extern, task 7); the PC reaches 1 of 6 checkpoints). 296 of 512 pages are compared (excluded:
kernel 16, stack 16, window leftovers 184: the window rule). **Two pages differ**, both understood, neither a bug of the PC:
- `0x80098000-0x80098FFF`: exactly **one word**, `0x80098730`, Redux holds `0xBFC03D60` (a BIOS address), the PC holds zero. It is the `ra` that crt0's startup
  stores for its later return (`sw ra, ...` into `D_...8730` before `InitHeap`, in `psyq_crt0.s`); the PC does not run crt0 and the value is the BIOS's.
  Everything else of the page, the whole crt0-cleared range (`0x80098158-0x800C5688`, one nonzero word at checkpoint 0: this one) and the `.data` before it, is equal.
- `0x800F0000-0x800F0FFF` (one 4 KiB page; the difference is in its first 2 KiB): Redux holds **2,048 bytes** (one CD sector's worth; 511 of the page's first 512
  words nonzero, the rest zero), the PC zero. The page has the same hash at all six of Redux's checkpoints. That shows it is **stable at those six moments**, not that
  nothing writes it (a write in between, or one that restores the same bytes, would not show). The plausible diagnosis is residue of the previous program (LOGO,
  `LoadExec`'s loader; `include/memmap.h` names `0x800F0000` as LOGO's sector buffer), outside the EXE image and the stage window. It is a diagnosis, not a
  measurement: what would establish it is write tracing (a Redux write breakpoint on the range from reset to checkpoint 0 and on, naming the writer) or a
  provenance check (LOGO's own run writing the sector there), and whether a later game or chunk load owns the range.
Not excluded yet (`config/pc_ram_excluded.yaml` is the user's acknowledgement and is not edited here). For `0x80098730` the review's recommendation is a
**four-byte comparison exclusion** (class `kernel`, the BIOS return address crt0 saves) once the comparison goes below page granularity (the 64-byte/word
narrowing step); a page-level entry would hide the `.data`/`.bss` boundary page's real content. The alternative is an explicit, documented start-up contract in
which the PC writes the pinned BIOS return address itself (`0xBFC03D60`: no `.text` entry of OpenBIOS's `openbios.map` covers it, so it is most likely the retail BIOS's); that value is an oracle-specific compatibility constant (neither a host pointer nor derivable from
the EXE header), so it is only acceptable as that documented contract, **never as a measured constant inserted to make the comparison MATCH**. For
`0x800F0000-0x800F0FFF` choose the exclusion only after its producer is established (above): fixed, or conditional on the range not yet being owned by a
load; a precise class (`loader-leftover`) says more than `host-value`, and no copied game or RAM bytes may reproduce the residue.
Before the word masks (ramexcl r1), `make pc-ramhash` reported these two pages as the difference (now narrowed to 33 lines: `0x80098700-0x8009873F` (1 line) and `0x800F0000-0x800F07FF` (32 lines)).
**Evidence for `0x800F0000`** [M] (ramline r1: a Redux write breakpoint over `0x800F0000-0x800F07FF` and Write breakpoints on the DMA channel base registers, reset to checkpoint 5;
single values only): the producer is **CD DMA (channel 3) pointed at `0x800F0000`, 954 times between frames 722 and 1170, issued from `pc=0x800151CC`**, code that exists at that address only
while LOGO.EXE runs (ROCK_NEO.EXE loads over it later); the breakpoint also saw 1,978 CPU stores into the range, the last from `pc=0x80015214` (next to the DMA issuer; the first from
`pc=0x801C0D88`, not looked at further), and the line hashes equal checkpoint 0's at all six checkpoints. So the producer is LOGO's sector reader and the range is its buffer left over
by `LoadExec`, which the PC never runs; that a later store restoring equal bytes is excluded is not shown. **Proposed exclusions (added as word masks by ramexcl r1, "Word masks" below)**: (1) `lo: 0x80098730, hi: 0x80098733, class: kernel, reason:
"crt0 stores the BIOS-supplied return address here before main (Redux 0xBFC03D60); the PC has no BIOS caller"`: needs word-granular exclusions in the comparer (it takes page ranges only today; the line
files make a 64-byte granularity possible, a word one needs the words); (2) `lo: 0x800F0000, hi: 0x800F07FF, class: loader-leftover` (a new class), `reason: "LOGO.EXE's CD sector buffer: CD DMA 3
into it 954 times before LoadExec, unchanged to checkpoint 5; the PC boots ROCK_NEO.EXE directly"`, conditional on nothing else owning it (a write after `main` to the range would be hidden:
the comparer would keep the page range `0x800F0800-0x800F0FFF`, which matches today). The same class would cover the 13 window ranges of LOGO's STR buffers at checkpoints 4 and 5 (5,122 lines,
`0x80108000-0x8018AFFF` in 13 pieces: `redux.lines.json` against checkpoint 0 gives them: every line equal to Redux's own checkpoint-0 line while the PC's is zero).


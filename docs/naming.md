# Naming

Conventions are in `CLAUDE.md` ("Conventions → Names"); this file says where names live, how a rename flows through the
repo, and records the source of every name. No name goes into the symbol files without a row here.

## Rules
- **A name needs a source.** Either an attested Capcom name (cite the TCRF page or excerpt in the table: a fact, never pasted
  text; `docs/legal.md`) or `behaviour: <one line>` from reading our own C or asm. A wrong name is worse than none: when the
  one line is not honest, keep `func_` / `D_`.
- Capcom style `Subsys_verb_noun` for functions (`Cd_` for the CD loader), `Subsys_noun` for data. A name that only spells a
  code the code uses (`Cd_enqueue_4`) is allowed while the meaning is open; rename it when the meaning is known and say so in
  the row.
- Only a **plain-C (MATCHING) function** gets a name for now (a FUNCTIONAL one gets a proposed name, "The naming pass" below). An `INCLUDE_ASM` function keeps `func_XXXXXXXX` until it is C
  (see "Renaming an `INCLUDE_ASM` function" below if one has to be named earlier). Data may be named as soon as its meaning is
  certain, without changing its C type or access shape.
- Struct and type work is a separate step; a rename changes no type.

## The naming pass: every finished function (user decision 2026-10-12)
A function is **finished** when it is MATCHING, or FUNCTIONAL with its equivalence test. Each finished function gets, in its own
`[sym]` commit after the conversion commit (one commit may cover the functions of one task in one unit):
- **A comment for humans**, a block above the definition (above the `#ifdef NON_MATCHING` for a FUNCTIONAL one): what the function
  does in plain words, its arguments and return value, the globals and records it reads or changes, and when it runs (its caller,
  the path or state it belongs to) where that is known. Say what is not known rather than guess. It is separate from the codegen
  comments on matching forms and never quotes asm or game bytes (`docs/legal.md`).
- **A name**, under the rules above: only when the one-line behaviour is honest, otherwise `func_` stays and the comment says why.
  A MATCHING function is renamed now ("Renaming a symbol" below, all four steps: the PC harness keys on the name too). A
  FUNCTIONAL function is not renamed yet (its `INCLUDE_ASM` side and its PC test harness would both move): the comment and a row
  here give the **proposed** name (`proposed` in the Source column), and the rename happens when it matches.
- **Readable variables** (user decision 2026-10-12: every variable named for what it does):
  - *Locals and parameters* (`arg0`, `temp_v0`, `var_s0`, `sp10`, m2c's defaults): every one gets a name for its role (`obj`, `count`,
    `i`, `angle_y`, `out_pos`). The names never reach the object code (a `static` local does: it is a symbol, rename it as a global), so this is always possible and needs no table row; `make check`
    proves the bytes did not change. Keep the declaration order and types as they are (those can change the code), avoid shadowing a
    global or another local, and leave the codegen comments in place.
  - *Globals* (`D_800XXXXX`) the function reads or writes: a name when the meaning is certain (the rules above, a table row, "Renaming
    a symbol" with its PC step; the PC side also keys data names in `config/pc_native_data.yaml` and `config/pc_lint_acknowledged.yaml`).
    One that is not certain keeps `D_` and the function's comment says what it holds as far as known.
  - *Struct fields* (`f0C`, `unk_10`) the function uses: a name when the meaning is certain, with a short comment on the field in its
    header giving the evidence (which function reads or writes it and how); every user of the field moves with it in the same commit,
    and `make pc-check` + `make pc-test` prove the PC side (`PS1_LAYOUT` sizes do not change). An unknown field keeps its offset name.
- A family's copies in several overlays share one name (one line in each overlay's symbols file) when their behaviour is the same.
- Haiku swarm workers do not name: a Sonnet pass names their functions.
- The reviewer checks each name and comment against the code.

### The save screen's real caller path (m7-card-t9p, 2026-10-12)
The SUPPORT screen (main state 5) and the loading task's steps it needs on the PC. MATCHING functions are renamed; FUNCTIONAL ones carry a proposed name in their comment and
get it when they match (the three `proposed` rows). No global or field was named: `D_80098A69` / `D_80098A6A` / `D_80098A6B` (phase, step, sub-step) are also the fade effect's bytes
(`func_80017C30`), so their meaning is not certain; the flag words `D_80098788`, `D_80098810`, `D_80098A72` have many users in the overlays.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80016160` | `Support_screen_state` | func | behaviour: main state 5 (`D_80082114[5]`; `func_800158F0` maps the request byte `Game_work+0x81 == 1` to it): loads the SUPPORT overlay (file 0xCE or 0xCF by stage), starts it (`Support_init`), runs its per-frame step until it answers with a destination, then returns to state 3. The stage objects that write the request byte are nine overlay functions (`docs/pc-card.md` T9p) |
| `0x801D8130` | `Support_init` | func | behaviour: the SUPPORT overlay's first entry (main calls it once): clears the overlay's 4 KB work area and the 0xA4-byte state block at `D_801DC208` through `func_800177CC` |
| `0x800181D4` | `Load_screen_begin_step` | func | behaviour: entry 7 of the loading task's step table: after the frame's buffer byte turns non-zero it clears the two display records' offsets and flags, sets three busy flags and builds the loading screen's primitives (`func_800196A0`); sub-state 1 advances the step. Same code as entry 0 `func_800180D4`, which gets the name when it matches |
| `0x80019210` | `Load_screen_bands_close` | func (proposed) | behaviour: entry 5 of the step table: two grey bands (POLY_G4) close from the top and bottom of the screen over 60 frames (`D_80098A6C` counts down), then the fade overlay is turned on and the step advances. FUNCTIONAL, `src/pc/functest/func_80019210.c` |
| `0x8001840C` | `Load_screen_end_step` | func (proposed) | behaviour: entry 8, the last step: waits for the buffer byte, resets the two display records' offsets and clip flags, clears the busy flags and ends the loading task (`func_80012ECC`). FUNCTIONAL, `src/pc/functest/func_8001840C.c` |
| `0x8003A744` | `Light_fixed_models` | func (proposed) | behaviour: sets the GTE back colour, light matrix and colour matrix from the lighting globals, then hands every eight-byte item of the six headers at `DRAW_LIST_FIRST` (0x801F6048) to `func_8003A918`; the twin of `func_8003A538` (the stage's list at `D_8013A004`, would be `Light_stage_models`). FUNCTIONAL, `src/pc/functest/func_8003A744.c` |

### The card screens' route through the SUPPORT overlay (m7-card-t9q, 2026-10-12)
The six stops of the `--support-at` path in the SUPPORT overlay (`docs/pc-card.md` T9q). Two MATCHING functions are renamed; `func_801D85D4`, `func_801D82DC` stay `func_` (the entry of
the tables or the step of the screen they are is not identified); the two FUNCTIONAL ones carry no name yet (`func_801D8490` a proposed one). No global was named: the buffers at `0x801EE000` /
`0x801EE800` are called "command buffers" in comments only (their words 0x112003 / 0x52003 look like commands, but no reader of them was traced), and the constants `SUPPORT_CMD_A`, `SUPPORT_CMD_B`,
`SUPPORT_TEXT` in `include/memmap.h` are tentative.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8594` | `Support_call_handler_a` | func | behaviour: calls the handler the table `D_801DC19C` gives for the low byte of `D_801EE008` (the first buffer's +8) with the buffer's address; the first of the four routines of `func_801D8490` |
| `0x801D86C4` | `Support_call_handler_b` | func | behaviour: the same for the second buffer (`D_801DC1A8`, `D_801EE808`, `0x801EE800`) |
| `0x801D8490` | `Support_draw_frame` | func (proposed) | behaviour: runs the four routines (the two above, `func_801D8524`, `func_801D8564`), then links the big ordering table of the current buffer (scratchpad byte 0) into entry 4 of the display buffer's table. FUNCTIONAL, `src/pc/functest/support_func_801D8490.c` |

## File names (user decision 2026-10-12)
A `src/**/game_XXXXXXXX.c` or `text_XXXXXXXX.c` file that holds **one understood subsystem** gets a descriptive name (`cd_loader.c`
style: lower case, the subsystem's name); a file of mixed subsystems keeps its address name until it is understood well enough to
name. A rename is its own commit, done between batches (no lane editing the file), and moves every consumer of the old path or stem:
- the file itself (`git mv`), the splat C and `.rodata` segment names (`config/splat.us.*.yaml`), and the folder strings of its
  `INCLUDE_ASM` / `INCLUDE_RODATA` lines (the nonmatchings directory is named after the segment);
- the per-file entries in `config/compilers.yaml`, `config/shift_acknowledged.us.yaml` and `config/pc_lint_acknowledged.yaml`
  (generated acknowledgement files through their own documented update procedure, not by hand);
- the PC side: `tools/pc/configure_pc.py` (`FUNCTEST_DOUBLES` keys on source paths, and a double whose object path vanished is
  skipped without an error);
- repository-dependent tests that name real paths or unit stems (`tests/test_configure.py`, `test_compilers_config.py`,
  `test_next.py`, `test_progress.py`, `test_permute.py`, `test_expected.py`, and any other the search finds);
- the docs that name the file.

Then `grep -rn '<old stem>' --exclude-dir={asm,build,expected,extract,assets,disks,bin,.venv} .` must find only history
(handoffs, past task files), and `make check`, `make pc-check`, `make pc-test` and the pytest suite must pass.

## Where names live
`config/symbols.us.main.txt` (splat's `symbol_addrs_path` for the main EXE; `symbols.us.logo.txt` for LOGO), one line
`name = 0x8XXXXXXX; // type:func` (data: no attribute). The overlay splat configs list the main file too, so overlay asm
that calls a named main function uses the name and links. Do not write `word:` or any other `key:` in a comment: splat
parses it as an attribute and stops (`Missing attribute value in 'word:'`).

## Renaming a symbol (what the build does)
1. Add the line to the symbols file. `configure.py` re-runs splat when that file's mtime is newer than splat's stamp
   (`splat_inputs`: the yaml, the symbol files, the EXE), so a plain `make` does it, for the main unit and every overlay.
   Splat does **not** re-run for a change in a C file alone.
2. Replace the name in every C file (`src/`, a word-boundary replace of `func_XXXXXXXX` / `D_XXXXXXXX`; asm callers need
   nothing: they are regenerated) and in the docs that name it (`docs/hard.md` bodies; its `###` headings are
   `INCLUDE_ASM` functions, which keep their `func_` names).
3. `make check`. The names change no byte: the object code, the EXE, the overlay payloads and the disc come out identical.
   Also `make expected`: `tools/permute.py` (and `tests/test_permute.py`) refuse an `expected/` older than the symbols file.
4. **The PC side keys on the name too** (`make check` does not build it): `tools/pc/configure_pc.py` (`FUNCTEST_DOUBLES` and its
   real aliases, the main and overlay `--wrap` lists), `src/pc/functest/` (the test file, its doubles, `__wrap_func_X` /
   `__real_func_X`, which a word-boundary replace of `func_X` misses), shared declarations in `include/`, and any other harness
   reference (`grep -rn 'func_X' src include tools tests config`). Update every one, then `make pc-check` and `make pc-test`.
   This applies to every rename, a MATCHING function's included and a FUNCTIONAL one's when it matches.

What happens elsewhere (measured on the loader rename):
- **Plain-C function:** splat writes no `nonmatchings/<unit>/<name>.s` for a function the C file defines (it looks for an
  `INCLUDE_ASM` of that name). The old `func_XXXXXXXX.s` stays on disk, stale and gitignored; nothing reads it.
  `expected/` (objdiff's full disassembly) and the asm callers get the new name.
- **Data:** splat splits `.data` at every address something references, so a table indexed from an interior address has
  its own auto symbol (`D_80082CD8`, 8 bytes into `Cd_file_table`, `D_800A3A50` in `Cd_request_queue`). Either name it
  (the C then uses that name, no size needed) or give the containing symbol a `size:` in the symbols file: splat then
  writes `Cd_file_table + 0x8` and the C can say `Cd_file_table[i].first4` with the relocation matching (done for
  `Cd_file_table` 0xBA0 and `Cd_request_queue` 0x100; `Cd_file_table_first4` was removed).
- **`INCLUDE_ASM` function:** splat decides whether to write `<name>.s` by finding `INCLUDE_ASM("<dir>", <name>)` in the C
  file. Rename only the symbols line and splat leaves `func_X.s` (old label) in place while callers `jal <name>`: an
  undefined symbol at link (reasoned from the files, not built). Rename the `INCLUDE_ASM` line to the new name **and** touch/edit the symbols file so splat re-runs
  (verified: `<name>.s` appears with `glabel <name>`). The old `.s` is stale again.
- Tools: `tools/diff.py`, `tools/next.py` (same scores and the same HARD/BLOCKED lists before and after the loader renames,
  main and ovl-stage), `tools/progress.py`, `tools/gprobe.py`, `make report`, `tools/permute.sh --prepare` all work with a named
  function. Known soft spots, not blocking: `tools/decompile.py` types an unknown name `func_*` as a function and any other
  unknown address-taken name as `extern s32` (`fix_declaration`); `tools/permute.py` derives a function's address from its
  `func_XXXXXXXX` name only to resolve branches to labels in a neighbouring function (`text_base`), so a named function with
  such a branch may fail its target check (not exercised).

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8001B3E4` | `Cd_loader_init` | func | behaviour: `CdInit` retry loop, resets the loader's state and zeroes the request queue, sends CdlSetmode (0xE) |
| `0x8001B4CC` | `Cd_state_read_buffer` | func | behaviour: four-step state handler: wait for the drive, `Cd_set_mode(0xA0)`, start the buffered read of file `[req+4]` into `[req+8]` (installs `Cd_ready_cb_buffer`), wait up to 0x96 frames (error bit 2), finish |
| `0x8001B858` | `Cd_state_dispatch` | func | behaviour: calls the handler `D_80087670[<request word at +8>]` |
| `0x8001C7F0` | `Cd_sync_cb_advance` | func | behaviour: sync callback `Cd_state_seek` installs: advances `Cd_state` and clears the sync callback |
| `0x8001C824` | `Cd_state_seek` | func | behaviour: four-step state handler: converts the sector number at `[req+8]` with `CdIntToPos`, issues command 0x16 (SeekP in psx-spx; SeekL is 0x15), waits for the sync callback (0x96-frame timeout, error bit 2), then finishes the request |
| `0x8001CAAC` | `Cd_request_finish` | func | behaviour: removes the head record of `Cd_request_queue` (shifts the rest down 0x10, steps `Cd_request_tail` back), resets `Cd_state` and the sub-state |
| `0x8001CB30` | `Cd_pause_plain` | func | behaviour: clears `Cd_error_flags`, the ready callback, installs `Cd_sync_cb`, issues command 9 (CdlPause); unlike `Cd_pause_drive` it has no volume loop, no bit-0x8000 update at 0x800AD142 and does not clear `D_800988D0` or `D_80098AB8[0]` |
| `0x8001CB7C` | `Cd_pause_drive` | func | behaviour: runs `Cd_set_mix_volume` for 0x7F down to 1, sets bit 0x8000 of the word at 0x800AD142, clears `Cd_error_flags` and the ready callback, installs `Cd_sync_cb`, issues command 9 (CdlPause); does not touch the queue (`Cd_request_finish` does). The task brief proposed `Cd_request_finish` for this address; the code pauses the drive and leaves the request alone |
| `0x8001CC08` | `Cd_sync_cb` | func | behaviour: CdSync callback: clears itself; result 2 (CdlComplete) sets the ready word at 0x80098964 and clears the busy byte, any other result sets busy 0x80 and error bit 8 |
| `0x8001CD60` | `Cd_ready_cb_buffer` | func | behaviour: CdReady callback (result 1 = CdlDataReady) that copies sectors into the caller's buffer, checking the sector position and the first word against the file table; errors set `Cd_error_flags` |
| `0x8001D078` | `Cd_ready_cb_ring` | func | behaviour: CdReady callback that reads each sector into `Cd_sector_ring[Cd_ring_write_idx]`, checks its position, marks the slot in `Cd_ring_flags`; a slot still full sets error bit 1 |
| `0x8001D254` | `Cd_control_retry` | func | behaviour: spins on `CdSync(1)`, then on `CdControl(cmd, param, result)` until the command is accepted |
| `0x8001D2BC` | `Cd_control_b_retry` | func | behaviour: as `Cd_control_retry` with `CdControlB` |
| `0x8001D324` | `Cd_set_mode` | func | behaviour: if the byte differs from `Cd_mode`, stores it and sends CdlSetmode (0xE); sets the loader's wait counter to 2 when bit 0x80 changes |
| `0x8001D394` | `Cd_set_mix_volume` | func | behaviour: fills the four CdlATV bytes (0x800AD154..57) from the argument, all four when bit 0 of the word at 0x800AD142 is set, else bytes 0 and 2 only, then `CdMix` |
| `0x8001D414` | `Cd_enqueue_4` | func | behaviour: appends the record {4, a, b} at `Cd_request_tail`; code 4 is a read of file `a`, no semantics claimed beyond the code |
| `0x8001D440` | `Cd_enqueue_6` | func | behaviour: appends the record {6, a}; named by its code |
| `0x8001D468` | `Cd_enqueue_1` | func | behaviour: appends the record {1, a, b}; named by its code |
| `0x8001D494` | `Cd_enqueue_2` | func | behaviour: appends {2, a, b, c}; if b is 1 it first scans the pending records from the second one (`Cd_request_queue[1]`, the head is not looked at) up to `Cd_request_tail` and removes each code-2 record whose third word is 1, shifting the later records down by 0x10; the scan steps on after a removal, so the record that moved into the removed slot is not tested |
| `0x8001D58C` | `Cd_enqueue_4_id` | func | behaviour: appends a code-4 record built from a packed id (bits 28-29 table, 16-27 index, 0-15 record; tables `D_80088F9C`, `D_80088EF8`), saves the id and the current request's words 2 and 3 |
| `0x8001D6D8` | `Cd_enqueue_7` | func | behaviour: appends {7, -, a}; first scans the pending records from the second one (`Cd_request_queue[1]`, the head is not looked at) up to `Cd_request_tail` and removes each code-7 record found, shifting the later records down by 0x10; the scan steps on after a removal, so the record that moved into the removed slot is not tested (adjacent code-7 records can survive) |
| `0x8001D7AC` | `Cd_enqueue_7_file` | func | behaviour: `Cd_enqueue_7` with the lba of file table entry `a` |
| `0x8001D7E4` | `Cd_wait_idle` | func | behaviour: calls `func_80012E98(1)` until `Cd_request_tail` reaches the start of the queue |
| `0x8001D838` | `Cd_is_busy` | func | behaviour: nonzero while the queue holds a record (`Cd_request_tail` != queue start) |
| `0x80082CD0` | `Cd_file_table` | data | behaviour: 248 entries of {lba, size, first4} (12 bytes), indexed by file id; CLAUDE.md "Key facts" and the loader's reads (`Cd_file_table[idx].lba`, `.first4`; the `first4` column once had its own symbol) |
| `0x800988EC` | `Cd_mode` | data | behaviour: the CdlSetmode byte the loader last sent (`Cd_set_mode`, `Cd_loader_init` pass its address as the parameter) |
| `0x8009896C` | `Cd_error_flags` | data | behaviour: bits OR-ed in by the sync/ready callbacks when a command or read goes wrong (1, 2, 4, 8, 0x20, 0x40), cleared when a request starts |
| `0x80098998` | `Cd_ring_write_idx` | data | behaviour: slot index into `Cd_sector_ring`, advanced and wrapped at 10 by `Cd_ready_cb_ring` |
| `0x800989A4` | `Cd_request_tail` | data | behaviour: the `Cd_enqueue_*` functions write a record here and advance it by 0x10; `Cd_request_finish` steps it back |
| `0x800989C4` | `Cd_state` | data | behaviour: step counter of the running state handler (0..3), advanced by the handlers, reset by `Cd_request_finish` |
| `0x80098A84` | `Cd_cur_request` | data | behaviour: pointer to the request record being served, the head of `Cd_request_queue` |
| `0x80098B38` | `Cd_ring_flags` | data | behaviour: one byte per ring slot, set to 1 by `Cd_ready_cb_ring` once the slot holds a sector |
| `0x800A3A40` | `Cd_request_queue` | data | behaviour: array of 16-byte records, `Cd_loader_init` zeroes it, a zero first word ends the list |
| `0x800B5DB0` | `Cd_sector_ring` | data | behaviour: ten 0x800-byte slots filled by `Cd_ready_cb_ring` (the buffer reader uses the first as header scratch) |

All the `Cd_*` rows above are in `src/main/game_80017618.c` (the CD loader, M4). Their addresses are the original ones; the unit's
own `INCLUDE_ASM` functions (`func_8001B89C`, `func_8001BB4C`, `func_8001C95C`, `func_8001CC7C`, `func_8001CF98`)
keep `func_` names: they are not C yet. Left unnamed on purpose, although they are C: `func_8001D648` (builds the argument of
`Cd_enqueue_7` from a packed id; its name is kept), `func_8001B4C4` and
`func_8001B63C` (empty), `func_8001B644` and `func_8001B6FC` (the same state machine with the stored value 1 and 2 into
`D_80098B42`, whose meaning is open), `func_8001B7B4` (a toggle of two saved words), `func_8001D854`, `func_8001D878`,
`func_8001D974`, and the globals `D_80098964`, `D_800988C0`, `D_80098828`, `D_800989C8`, `D_80098B42`, `D_80098A98` (meaning
not certain from the C).

Three globals named in M5 that are not CD-loader names (their users are other units):

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80098B48` | `Sound_voice_priority` | data | behaviour: 0x18 bytes, one per SPU voice (index = voice 0..23, `& 0x1F` of a request byte). `func_8001A744` stores the low nibble of the request's byte +2 at `[voice]` just before `SpuSetKeyOnWithAttr`; `func_8001A834` reads it and, while `SpuGetKeyStatus` says the voice is still keyed on, refuses (returns 0) a request whose nibble is lower. "Priority" is the reading of that compare, not an attested name. It is not a menu variable: the word at 0x80098B5C is voice 20's slot, which a menu sound effect fills with 7 |
| `0x800C1B60` | `Game_stage` | data | behaviour: signed byte at `Game_work+0x50` (`Game_work` 0x800C1B10). The stage-entry function `func_8001F23C` loads it (`lb`) and uses it as the index into `D_800896D4` (halfwords, by 2) and `D_800893BC` (pointers, by 4); `Game_work+0x51` (0x800C1B61) is the area read beside it; `docs/stages.md` ("$s1 as a stage index"). Values seen on the original disc: 0 before the game's overlay runs, 1 while the title screen shows (the title is stage 1's overlay, `st01`), 0 on the New Game menu and in the first stage's opening. It is the stage index, not a title flag |
| `0x80098888` | `Frame_vsync_count` | data | behaviour: a word. `func_800123FC` (installed with `VSyncCallback` by `func_80011F04` and `func_80012C80`) adds 1 and returns it, once per vsync; the main loop `func_80011C90` spins until it is >= the byte at `0x1F800001` (scratchpad, the frames-per-update count) and then stores 0 (`0x80011D0C`). So it counts vsyncs since the last game frame ended, and the main loop's zeroing is the game-frame heartbeat. Seen in Redux on the original disc (first stage, 600 vsyncs): a value other than the previous one + 1 (a zeroing) at least every 14 vsyncs, usually every 1-2; with the guest looped on a `j .` the count kept rising by 1 each vsync and no zeroing was seen in 300 vsyncs while the RAM checksum changed every vsync. Name is behavioural, not attested |
| `0x800B51B0` | `PL_WORK` | type | TCRF's published source excerpts name the player work type `PL_WORK` (CLAUDE.md "Names", `docs/PLAN.md` "Names"); behaviour: the 0x5F4-byte record at `Player_work` shares the actor mover part (pos 0x14, fix 0x1C, rot 0x54) with the stage records. The type is `include/plwork.h`; the symbol keeps `D_800B51B0` (its other members have their own symbols, `D_800B51C4`, `D_800B521E`), no rename |

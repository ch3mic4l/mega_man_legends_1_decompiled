# Naming

Conventions are in `CLAUDE.md` ("Conventions → Names"); this file says where names live and how a rename flows through the
repo. The source of every name is a row in `docs/naming/<unit>.md` (split per unit 2026-11-27, m7-namesplit1: "## Names" at the end);
no name goes into the symbol files without one. A new row goes in its unit's part, under its task's heading.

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
- **Vertical direction: negative Y is up** (world and actor positions, `vy`, velocity and offset fields; `docs/playthrough/1-forest-cardon.md`;
  `Offset_rotate_y` puts its `up` argument unchanged into `vy`). A name or comment that says rise, fall, up, down, ascend,
  descend or sink cites the sign it rests on (a positive Y step moves down); when unsure, use a direction-neutral word (`vertical`).
  (m7-stgsingle13 review, 2026-11-21: four st17 orbit names and two spark comments had the direction swapped.)
- **Same-unit family copies: the suffix rule** (orchestrator 2026-11-24 04:27, m7-extfam2 r1 question 1; after st0b
  `St0b_start_mode_1_anim_1_script_row_0_a`/`_b`). A unit links its functions into one namespace, so two copies of one family (the
  same masked asm, `tools/families.py --extent`) in one unit cannot share the family name. A reviewed name never changes. Within one
  unit, the lowest-address copy that lacks a name takes the plain family name if the unit does not have it yet; every further copy
  in that unit takes `_b`, `_c`, ... in address order. When the unit already has the plain name, the new copies start at `_b`
  (a suffix the unit already uses is skipped). The copy's comment says which copy it is and what differs from the others, if anything
  (its own tables, a callee in another pool). Exception (orchestrator 2026-11-30 06:2x, m7-namepass11fix1 question 2; as the
  overlay-copy rule, user 2026-11-24 10:30): when the family name names a copy's own data or callee rather than the shared body
  (`Bearing_step_pitch` / `Bearing_step_yaw` step different angles through different callees), the copy takes a behaviour name; its
  comment names the family and what differs.
- **Overlay and LOGO copies of main functions** (user 2026-11-24 10:30; m7-extfam4 r1 question 1). An overlay links into its own
  namespace and cannot reuse a main name, so a copy of a main function (the same masked asm, `tools/families.py --extent`) takes its
  namespace prefix (`Stg_` in the stages, `ShlNN_` in the shell overlays, `Logo_` in LOGO) plus main's name without main's subsystem
  prefix, when main's name describes the copy's body alone: `Math_distance_3s16` -> `Stg_distance_3s16` / `Shl05_distance_3s16`,
  `StgFx_countdown_next` -> `Stg_fx_countdown_next`, main `Frame_vsync_cb` -> `Logo_vsync_cb`. When main's name names its caller's
  context or main's own data rather than the body (main `Scene_run_takeoff_handler`'s "takeoff"), the copy gets a behaviour name in
  its namespace. Same-unit copies (two in one overlay, or a second copy inside main) follow the suffix rule above. A reviewed name
  never changes.
  Overlay data names must be unique across overlays (unit prefix `St<NN>_`, as namepass9 `72a5cc5ab1`); the `Stg_` family prefix is for functions, and `make check` enforces data-name addresses with `tools/dataclash.py`.
  LOGO copies of SDK functions take `Logo_` plus the SDK name without its leading underscore(s) (user 2026-11-24 13:45, m7-maincopy1 r1 question 3): `_SsVmKeyOffNow` -> `Logo_SsVmKeyOffNow`, `SpuGetVoiceEnvelope` -> `Logo_SpuGetVoiceEnvelope`.

## The naming pass: every finished function (user decision 2026-10-12)
`namepreflight` [F1] checks an overlay data name when all named siblings at the same slot share one stem after `StNN_`. If they disagree, any stem passes. A single named sibling counts as a consensus. Reuse the shared stem or write `Family exception: <reason>` in that symbol's naming row when the meaning differs, for example when a per-stage dispatcher table describes different content from its only named sibling.
A comment or naming row that claims dispatch or ownership ("the only handler", "calls the selected one", "owned by") cites the table slots or call-loop scope that supports it (retro 2026-11-30 #2).
A function is **finished** when it is MATCHING, or FUNCTIONAL with its equivalence test. Each finished function gets, in its own
`[sym]` commit after the conversion commit (one commit may cover the functions of one task in one unit):
- **A comment for humans**, a block above the definition (above the `#ifdef NON_MATCHING` for a FUNCTIONAL one): what the function
  does in plain words, its arguments and return value, the globals and records it reads or changes, and when it runs (its caller,
  the path or state it belongs to) where that is known. Say what is not known rather than guess. It is separate from the codegen
  comments on matching forms and never quotes asm or game bytes (`docs/legal.md`).
  **Short (user decision 2026-10-27):** about 4 lines or fewer: what the function reads, writes and calls, and when it runs. No
  step-by-step narration of a state machine or a formula (long summaries were wrong about 1 in 5 times as first written: scope, order,
  values, signedness). A case or state that needs saying gets one line naming its condition; masks as masks (`mask 0x08`), not bit
  numbers. Existing long comments stay (they were swept); new work and edits follow this rule.
- **A name**, under the rules above: only when the one-line behaviour is honest, otherwise `func_` stays and the comment says why.
  A MATCHING function is renamed now ("Renaming a symbol" below, all four steps: the PC harness keys on the name too). A
  FUNCTIONAL function is not renamed yet (its `INCLUDE_ASM` side and its PC test harness would both move): the comment and a row in
  `docs/naming/<unit>.md` give the **proposed** name (`proposed` in the Source column), and the rename happens when it matches.
- **Readable variables** (user decision 2026-10-12: every variable named for what it does):
  - *Locals and parameters* (`arg0`, `temp_v0`, `var_s0`, `sp10`, m2c's defaults): every one gets a name for its role (`obj`, `count`,
    `i`, `angle_y`, `out_pos`). The names never reach the object code (a `static` local does: it is a symbol, rename it as a global), so this is always possible and needs no table row; `make check`
    proves the bytes did not change. Keep the declaration order and types as they are (those can change the code), avoid shadowing a
    global or another local, and leave the codegen comments in place. In a **FAKEMATCH** body the locals and parameters that already have
    readable names may be renamed too (FMLOC-Q1 (a), user 2026-12-07): a consistent one-to-one rename in its own `[sym]` commit, no
    global, field, type or callee beyond ruling 18, proved by `tools/fakematch.py --check` and `make check` green at that commit; a
    local spelled like a member the body also uses (`clut` beside `p->clut`) cannot be told apart by the token check and keeps its name.
  - *Globals* (`D_800XXXXX`) the function reads or writes: a name when the meaning is certain (the rules above, a table row, "Renaming
    a symbol" with its PC step; the PC side also keys data names in `config/pc_native_data.yaml` and `config/pc_lint_acknowledged.yaml`).
    One that is not certain keeps `D_` and the function's comment says what it holds as far as known.
  - *Struct fields* (`f0C`, `unk_10`) the function uses: a name when the meaning is certain, with a short comment on the field in its
    header giving the evidence (which function reads or writes it and how); every user of the field moves with it in the same commit,
    and `make pc-check` + `make pc-test` prove the PC side (`PS1_LAYOUT` sizes do not change). An unknown field keeps its offset name.
- A family's copies in several overlays share one name (one line in each overlay's symbols file) when their behaviour is the same.
- Haiku swarm workers do not name: a Sonnet pass names their functions.
- The reviewer checks each name and comment against the code.

## File names (user decision 2026-10-12)
A `src/**/game_XXXXXXXX.c` or `text_XXXXXXXX.c` file that holds **one understood subsystem** gets a descriptive name (`cd_loader.c`
style: lower case, the subsystem's name); a file of mixed subsystems keeps its address name until it is understood well enough to
name. **Superseded for 1.0.1 (user 2026-12-20 23:2x: "make sure the files names are also renamed"):** every
`game_XXXXXXXX.c`, `text_XXXXXXXX.c` and overlay `text.c` (single-file or split: m7-textnames1) gets a descriptive name; a mixed file is named for what it
mostly holds or the place it serves (`st06/...`), honestly, never for a guess. A rename is its own commit, done between batches (no lane editing the file), and moves every consumer of the old path or stem:
- the file itself (`git mv`), the splat C and `.rodata` segment names (`config/splat.us.*.yaml`), and the folder strings of its
  `INCLUDE_ASM` / `INCLUDE_RODATA` lines (the nonmatchings directory is named after the segment);
- for an overlay whose splat yaml `tools/gen_ovl_yaml.py` generates (its marker line), the unit's row in `config/ovl_segment_names.yaml`
  (generated `text` / `text_<vram>` -> the new stem), which the generator applies so its output stays the committed yaml; `tools/rename.py file` writes it;
- the per-file entries in `config/compilers.yaml`, `config/shift_acknowledged.us.yaml` and `config/pc_lint_acknowledged.yaml`
  (generated acknowledgement files through their own documented update procedure, not by hand);
- the PC side: `tools/pc/configure_pc.py` (`FUNCTEST_DOUBLES` keys on source paths, and a double whose object path vanished is
  skipped without an error);
- repository-dependent tests that name real paths or unit stems (`tests/test_configure.py`, `test_compilers_config.py`,
  `test_next.py`, `test_progress.py`, `test_permute.py`, `test_expected.py`, and any other the search finds);
- the docs that name the file: not in the rename task (`tools/rename.py file ... --no-docs`), but once after the last rename set has
  landed, with `tools/renamedocs.py BASE..TIP --write` (m7-renametool20a; its docstring lists the dated records it never reads).

Then `grep -rn '<old stem>' --exclude-dir={asm,build,expected,extract,assets,disks,bin,.venv} .` must find only history
(handoffs, past task files), and `make check`, `make pc-check`, `make pc-test` and the pytest suite must pass.

Done with `tools/rename.py file OLD NEW --unit main` (names1 r1, 2026-10-12; `docs/commands.md`), one `[sym]` commit each:

| Old | New | Why |
|---|---|---|
| `src/main/game_80031418.c` | `src/main/pool_alloc.c` | the four pool allocators `func_80031418`, `func_80031498`, `func_80031518`, `func_80031598`: each takes the first free slot of a fixed pool (in-use bits in a global word), clears its header and returns it; the file is the `-G0` cut (D1 amendment, `docs/compiler.md`) | <!-- rename:keep -->
| `src/main/game_800341BC.c` | `src/main/nearobj_table.c` | `func_800341BC` and `func_8003430C`: append one or two records to the near-object table `D_800A2F48` (`include/nearobj.h`); the second `-G0` cut | <!-- rename:keep -->
| `src/main/game_800320B8.c` | `src/main/actor_anim.c` | an actor record's animation and pose: choose an animation and entry (`func_800320B8`, `func_800321C8`, `func_800322A8`), step it (`func_8003234C`, `func_80032488`, `func_80032538`, `func_800323FC`), build the pose with the matrix stack (`func_800325D4`, `Actor_anim_decode_frames`, `Actor_bone_pose_build`, `Actor_pose_stack_reset`..`func_80033598`) | <!-- rename:keep -->

Kept by names1 r1 (reasons in its report); all of them were renamed by m7-filenames1 r1 (2026-12-21) and are listed here by their new names (the OLD -> NEW table with a reason per file: `docs/naming-log/main-80010000.md`, "m7-filenames1 r1"; it also covers support, shl_02-shl_0d, st00-st04): `motion_script.c` (stage-object set-up, motion script, handler dispatch and the scene start object: two subsystems), `pool_bearing.c` (pool allocators and frees for six pools, then the bit-set clean-up and angle/vector maths), `effect_scale_radial.c` (handler dispatchers and small handlers of several objects; most functions are asm), `stage_fx.c` (the stage effect records' dispatchers and handlers: several different objects, only their dispatch shape in common), `game.c` and `game_envelope.c` (already named), `stage_sounds.c`, `memcard_save.c`, and the files a lane edits (`game_states.c`, `cd_loader.c` (the CD loader: renamed when the decomp lane has finished with it), `nearobj_collide.c`, `camera.c`, `actor_actions.c`, `weapon_attacks.c`, `collide_moji_hud.c`). LOGO's `src/logo/main.c` is the whole LOGO executable (pad, CD, SPU set-up and the logo screen): kept.

## Where names live
`config/symbols.us.main.txt` (splat's `symbol_addrs_path` for the main EXE; `symbols.us.logo.txt` for LOGO), one line
`name = 0x8XXXXXXX; // type:func` (data: no attribute). The overlay splat configs list the main file too, so overlay asm
that calls a named main function uses the name and links. Do not write `word:` or any other `key:` in a comment: splat
parses it as an attribute and stops (`Missing attribute value in 'word:'`).

Declarations of the split overlays `st0c` and `st1b` live once per overlay in `include/ovl/st0c_decls.h` and `include/ovl/st1b_decls.h`
(m7-headers16: the types and asserts, then the externs sorted by name, then the function prototypes sorted by name; every split `text_*.c`
includes it after its own includes; a new extern or prototype of these overlays goes there, in its sorted place, not into a `.c` file).
Scalar externs whose address is used are declared as arrays (`extern u8 Flutter_pool_20_handler_rows[];`), so an `&` of them stays a plain pointer; a
byte view of a record that does not follow the record's type carries `/* PS1-layout */` (C7).
The same holds for `st0e`, `st1a`, `st06` and `st1d` (m7-headers17): `include/ovl/st0e_decls.h`, `st1a_decls.h`, `st06_decls.h` and
`st1d_decls.h`, one per overlay, written by hoisting every file-scope type, extern and prototype out of the overlay's `src/ovl/<ov>/*.c`
(the asm-only functions that were `()` there got their real parameter lists; a prototype whose parameter type would change a call site's
codegen, such as a `char` one, uses `s32`). A byte view the code really takes across a record's fields carries `/* PS1-layout */` or, when
the stage-record field at that offset has another type, `/* PS1-layout: fNN as <type> */`.

**Stage names** (m7-stageenum1, user 2026-11-14: keep the `stNN` ids, folders and symbols, add the names): the stage index
(`Game_stage`) has one name per unit in `include/stage_id.h` (`enum StageId`, `STAGE_<NAME> = 0xNN`, 31 units), and
`STAGE_AREA(stage, area)` names the stage+area halfword a few tests read as one value. Source: `docs/stages.md`, "Verified by
playthrough (2026-11)": the game's save-location label (`D_8008CE94[stage]`) where it names a place, else the scene the input
routes identified (`STAGE_TITLE`, `STAGE_ATTRACT_DEMO`, `STAGE_EPILOGUE`, ...; the labels there are `STAGEn` placeholders, and stage
0 shows the empty-slot label "No data."). Where two units share a label, the name says which one, from that table and its notes:
Cardon Forest is `STAGE_CARDON_FOREST` (st03, the island arrival) and `STAGE_CARDON_FOREST_FLUTTER` (st1b, where the takeoff scene
leads; its area 6 holds the Flutter); Clozer Woods is `STAGE_CLOZER_WOODS_SUB_GATE` (st0a, the user's mark) and `STAGE_CLOZER_WOODS`
(st11); Main Gate is `STAGE_OLD_CITY_SOUTH_GATE` (st12, the user's mark) and `STAGE_MAIN_GATE` (st1a, label and mark agree); City
Hall is `STAGE_CITY_HALL` (st06) and `STAGE_CITY_HALL_RETURN` (st0f, the return room); Uptown is `STAGE_UPTOWN` (st08) and
`STAGE_ART_MUSEUM` (st1c, the Kattelox Art Museum). The same names stand as `name:` in `config/overlays.us.yaml` (written by
`tools/inventory.py` from the header) and on the first line of each stage overlay's first source file. Code compares the stage byte
by these names, never by a raw number.

## Renaming a symbol (what the build does)

Use `.venv/bin/python tools/rename.py field TYPE OLD NEW --dry-run` to review member edits by declaring type, resolve any uncertain sites, then omit `--dry-run` to apply. What it resolves (offset asserts in PS1-only arms, `src/pc/` users, macro bodies) and what it keeps (`config/lint_baseline/`): `docs/commands.md`, the rename row.

1. Add the line to the symbols file. `configure.py` re-runs splat when that file's mtime is newer than splat's stamp
   (`splat_inputs`: the yaml, the symbol files, the EXE), so a plain `make` does it, for the main unit and every overlay.
   Splat does **not** re-run for a change in a C file alone.
   `config/symbols.us.main.extern.txt` holds overlay entry aliases needed by main callers; only main splat loads it.
   These are external references, not main definitions or family members. An overlay rename must update a matching
   name/address entry there too (`tools/rename.py` does this); inspect and update the main declaration and caller.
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

<!-- naming-split: the name rows live in docs/naming/<unit>.md (tools/namingsplit.py) -->
The name table is split per unit (m7-namesplit1, 2026-11-27; it had reached 3.3 MB): the rows of a unit are in `docs/naming/<unit>.md` (main's in `main-80010000.md`, `main-80040000.md` and `main-80080000.md`, by address), each under the section heading and table header it had here, and the prose of those sections is in `docs/naming/notes.md`. Find a row with `grep -rn 'ADDRESS\|NAME' docs/naming/`. A row whose Address cell names no unit is in `docs/naming/other.md`. Parts: [main-80010000](naming/main-80010000.md), [main-80040000](naming/main-80040000.md), [main-80080000](naming/main-80080000.md), [logo](naming/logo.md), [support](naming/support.md), [st00](naming/st00.md), [st01](naming/st01.md), [st02](naming/st02.md), [st03](naming/st03.md), [st04](naming/st04.md), [st05](naming/st05.md), [st06](naming/st06.md), [st07](naming/st07.md), [st08](naming/st08.md), [st09](naming/st09.md), [st0a](naming/st0a.md), [st0b](naming/st0b.md), [st0c](naming/st0c.md), [st0d](naming/st0d.md), [st0e](naming/st0e.md), [st0f](naming/st0f.md), [st10](naming/st10.md), [st11](naming/st11.md), [st12](naming/st12.md), [st13](naming/st13.md), [st14](naming/st14.md), [st15](naming/st15.md), [st16](naming/st16.md), [st17](naming/st17.md), [st18](naming/st18.md), [st19](naming/st19.md), [st1a](naming/st1a.md), [st1b](naming/st1b.md), [st1c](naming/st1c.md), [st1d](naming/st1d.md), [st1e](naming/st1e.md), [shl_02](naming/shl_02.md), [shl_03](naming/shl_03.md), [shl_04](naming/shl_04.md), [shl_05](naming/shl_05.md), [shl_06](naming/shl_06.md), [shl_07](naming/shl_07.md), [shl_08](naming/shl_08.md), [shl_09](naming/shl_09.md), [shl_0a](naming/shl_0a.md), [shl_0b](naming/shl_0b.md), [shl_0c](naming/shl_0c.md), [shl_0d](naming/shl_0d.md), [other](naming/other.md), [notes](naming/notes.md).

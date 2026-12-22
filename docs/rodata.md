# `.rodata` in the matching build (LOGO and main)

How the two EXEs' `.rodata` is split, migrated into functions and ordered by cc1, and which functions can therefore
become C in `src/main/game*.c`. Evidence is from the pinned `bin/gcc-2.7.2-psx/cc1` with the pipeline of
`CLAUDE.md` ("Compiler") and from the original `ROCK_NEO.EXE`; nothing here quotes game bytes.

## Mechanism

- `migrate_rodata_to_functions: True` in `config/splat.us.{logo,main}.yaml`. Each function's `.s`
  (`asm/us/<unit>/nonmatchings/<file>/func_X.s`) starts with `.section .rodata` and carries the jump tables (and
  strings) only that function references, then `.section .text`. `INCLUDE_ASM` splices both, so rodata follows its
  function's position in the C file, and once the function is C its tables leave with it: cc1 emits its own.
- Rodata splat cannot give to one function (a table read from several functions or only from `.data`) becomes an
  `INCLUDE_RODATA("<folder>", D_xxxxxxxx)` line in the C file, at the position splat picked. Main still includes
  `D_800102B0`, a 0x610-byte table `.data` points at. The exception-name pointer table `Debug_exception_name_table` has its own
  generated rodata object, `exception_names`. LOGO has no `INCLUDE_RODATA` inputs.
- The `.rodata` subsegments name the object each range belongs to. A dotted `.rodata` entry belongs to the C
  file of the same name; an undotted `rodata` entry is an asm object of its own. The linker script then has
  `game.c.o` and its 12 siblings, `game_envelope.c.o`, `psyq_rodata.rodata.s.o` in the original link order:

  | Unit | Range (vram) | Object |
  |---|---|---|
  | main | `0x80010000`..`0x800114a0` | the 13 `game*.c` files (game jump tables, the two blobs; table below) |
  | main | `0x800114a0`..`0x800114b8` | `game_envelope.c` (one jump table, `Scene_step_flutter_takeoff`) |
  | main | `0x800114b8`..`0x80011c90` | `psyq_rodata` (library strings and tables) |
  | LOGO | `0x80010000`..`0x80010018` | `main.c` (one game jump table) |
  | LOGO | `0x80010018`..`0x800107e8` | `psyq_rodata` |

  The boundaries come from which function each symbol is referenced from (`game*.c` functions, `Scene_step_flutter_takeoff`,
  everything else in `psyq_text.s`).
- LOGO's `logo_main` (`0x800107e8`, 0x104 bytes) used to sit inside the `rodata` segment as data words; the C
  segment now starts there (`func_800107e8` is one more `INCLUDE_ASM`, 34 LOGO functions).
- `INCLUDE_RODATA` in a `-G` unit (main) is a `__maspsx_include_asm_hack_<NAME>` wrapper function, like `INCLUDE_ASM`
  (`include/include_asm.h`). A top-level `__asm__` is emitted before every function body at `-G32`, i.e. ahead of the
  rodata of the functions that precede it in the source, which broke the order (first attempt: the build linked but
  the tables sat in the wrong place). `tools/progress.py` recognises the wrapper by `# mml-include-rodata` and counts
  it as no function.
- Overlays (44) are not migrated: their jump tables sit in `data` segments (`head`, `data`) and stay there.
  `migrate_rodata_to_functions: False` in their generated yamls is right; `tools/decompile.py` warns when a function
  uses a table from a data `.s`.

## How cc1 orders `.rodata` (2.7.2-psx, `-O2`, `-msoft-float`, unsigned char)

Measured on a scratch translation unit with strings, `const` arrays and `switch`es interleaved with functions:

- **`-G0` (LOGO, overlays): strict source order.** A function's string literals come just before its text, a
  `const` variable at its definition, a jump table right after the function's body. So a partly decompiled TU works
  at any position.
- **`-G32` (main): data first, functions after.** cc1 emits every variable definition and every string literal
  (those over 32 bytes; up to 32 bytes go to `.sdata`, and a `const` array of at most 32 bytes too) in source
  order **before the first function**, and the jump tables inside the function stream, in function order. So a TU's
  `.rodata` is `[all its strings and const data][its jump tables in function order]`. The original binary shows the
  same shape: the two data blobs first, jump tables after (a blob mid-tables, `D_800102B0`, marks a new TU).
- No float or double constant pool: with `-msoft-float` constants are immediates. Nothing to place for floats.
- Alignment: a jump table gets `.align 3`, a string `.align 2`. The original objects were placed at 4-byte
  alignment (`SUBALIGN(4)` in the linker script), so a TU whose rodata starts at 4 mod 8 has every table at 4 mod 8
  (`.align 3` is relative to the object's own section start).

## What this means for `src/main/game*.c` (13 files for 1119 game functions)

The original `game` code was several translation units, and cc1's `.align 3` is relative to the object's own
`.rodata`, so one file could not hold tables at both parities. T8 split `game.c` into **13 files** (`game.c` plus 12
`game_<text vram>.c` placeholders), with `game_envelope.c` unchanged. `make check` stays byte-identical, with the same
function and byte counts in `make progress`. The split changed no code; it moved `INCLUDE_ASM` lines and C functions
to the file of their address.

Every file's `.rodata` starts at the parity in the table, and every table of that file sits at that parity (a `-G32`
file's `.rodata` is `[its strings and const data][its jump tables in function order]`; see above). The split needs
no more than these 13 files: a file at 0 mod 8 unblocks nothing itself, but each 4 mod 8 file must end where the next
file's tables return to 0 mod 8.

| File | `.text` (vram) | `.rodata` (vram) | start mod 8 | functions | tables | text cut |
|---|---|---|---|---|---|---|
| `game.c` | `0x80011c90`..`0x80014ac0` | `0x80010040`..`0x800100b4` | 0 | 44 | 3 | first file |
| `motion_script.c` | ..`0x800155a4` | ..`0x80010138` | 4 | 6 | 2 | medium-high |
| `game_states.c` | ..`0x80017618` | ..`0x800101e4` | 0 | 32 | 6 | medium-high |
| `game_80017618.c` (now `game_80017618.c`, `game_8001DD88.c` and `game_8001DDE4.c`) | ..`0x8001f23c` | ..`0x800102b0` | 4 | 139 | 4 | medium-low | <!-- rename:keep -->
| `game_8001F23C.c` (now `game_8001F23C.c`, `game_8001FE38.c`, `game_8002037C.c`, `game_800203A8.c`, `game_8002C794.c`, `game_8002D004.c`, `pool_alloc.c` and `game_80031618.c`) | ..`0x800320b8` | ..`0x80010a94` (with the blob `D_800102B0`) | 0 | 176 | 6 | medium | <!-- rename:keep -->
| `game_800320B8.c` (now `actor_anim.c` and `game_8003450C.c`) | ..`0x80037534` | ..`0x80010b30` | 4 | 53 | 4 | medium-low | <!-- rename:keep -->
| `game_80037534.c` (now `game_80037534.c`, `game_8003B5B4.c` and `game_8003B8B0.c`) | ..`0x8003be40` | ..`0x80010b6c` | 0 | 77 | 2 | low | <!-- rename:keep -->
| `actor_actions.c` | ..`0x800426f8` | ..`0x80010cd0` | 4 | 100 | 11 | low-medium |
| `weapon_attacks.c` | ..`0x80043f34` | ..`0x80010d14` | 0 | 23 | 3 | medium |
| `stage_fx.c` | ..`0x80047318` | ..`0x80010d30` | 4 | 64 | 1 | medium |
| `effect_scale_radial.c` | ..`0x800485e4` | ..`0x80010d6c` | 0 | 20 | 2 | medium |
| `game_800485E4.c` (now `game_800485E4.c`, `game_8005ECE0.c` and `game_8006259C.c`) | ..`0x80064060` | ..`0x800113d8` | 4 | 342 | 14 | medium | <!-- rename:keep -->
| `memcard_save.c` | ..`0x80067ff8` | ..`0x800114a0` | 0 | 43 | 6 | medium |

The "text cut" column is the confidence in where that file's `.text` starts (see "Provisional" below). `game_envelope.c` follows (`0x800114a0`..`0x800114b8`, one table), then `psyq_rodata`.

**Forced (exact): the `.rodata` boundaries.** There are 11 places where the parity of the tables flips (every one of the
64 game tables is contiguous, with no padding between them, and each table word is a label) and the blob `D_800102B0`
(44 overlay path strings) follows tables at 4 mod 8, so a new file starts at or just before it (the ordering rule
puts its data ahead of its tables). splat's own "jumptables not aligned properly file-wise" warning (with
`find_file_boundaries`) names the same 12 places; it gives `0x800108c0` for the blob instead of its start. The
`.rodata` owner order of the functions matches the `.text` order everywhere, so the file order is the same in both.

**Provisional: the `.text` cuts.** The `.rodata` only says the cut lies between the last table function of one file and
the first table function of the next (a "window", from a few hundred bytes up to 0x11d10 bytes wide). Inside each window the cut
is chosen from the `.data` function-pointer tables (a table and the functions it lists and reads are almost always
one TU), the `.data`/`.sdata` order and the call graph; the rule is that the new file starts at the first function the
evidence ties to it, and every undecided function stays in the previous file. Confidence is the column above. A wrong
cut inside a window costs nothing now: no function in a window carries rodata, so the EXE is byte-identical wherever it
goes. It matters only when `.data`/`.sdata` definitions move into C, because
each TU's data must then be emitted in its own object, in order. Moving a cut is a yaml edit plus moving lines. The
weakest ones: `camera.c` (alternatives `0x80033d80`, `0x80037694`), `actor_actions.c` (`0x8003a264`,
`0x8003c07c`), `cd_loader.c` (`0x800175d8`, which would move three functions that look hand-written).
`ChrisNonyminus/mml1` (no license: a fact source only) has a segment boundary at `0x80014ac0` (an asm gap there, not a
`c` segment) and `c` segment starts at `0x800155a4` and `0x8003be40`; none of its boundaries contradicts the parity
rule, it has no rodata-based split, and external boundaries do not prove original TUs.

**The full split is deferred to the data work.** The windows hide same-parity TU boundaries that `.rodata` cannot show
(pointer-table groups and library-call clusters point to roughly 40 to 80 files in all; unverified). Matching gains
nothing from them today. Do them per area, as that area's `.data`/`.sdata` move into C, biggest windows first
(`0x800203a8`..`0x800320b8`, `0x800485e4`..`0x80064060`, `0x80043f34`..`0x80047318`). The files are named by the
vram of their first function (the CLAUDE.md default style); rename one in a `[sym]` commit when its role is certain.

What it does to the rules that used to block functions:

1. **Jump tables at 4 mod 8 now match** in their own file: the 33 functions that were blocked (36 tables) are in
   `motion_script.c`, `cd_loader.c`, `game_800320B8.c` (now `actor_anim.c` and `nearobj_collide.c`), `actor_actions.c`, `stage_fx.c` and
   `collide_moji_hud.c`, and all 58 functions with a jump table can become C. `next.py` reads the parity from each
   function's own `.s` relative to the file's `.rodata`, so it needed no change. A table in a wrong place shows up in
   `make check` as one 4 bytes off (measured before the split: `func_80040E9C` moved its table from 0x80010C54 to
   0x80010C58).
2. **A C function's strings and `const` data go to the top of its file's `.rodata`,** ahead of every `INCLUDE_RODATA`
   blob and every table of that file, while the original has them in front of their own TU's tables. There are now
   one or no blobs per file, so a string is blocked only when an `INCLUDE_RODATA` blob **of the same file** sits at a
   lower address (`tools/next.py`; the rule changed in the `[tools]` commit before the split). The exception names
   at `0x80010000` now link before `game.c.o` from a dedicated rodata object. This leaves the format string
   at `0x80010040` first in `game.c.o` and preserves the jump-table parity. No function past the first file has a string in `.rodata`
   (strings up to 32 bytes are in `.sdata`).
3. `D_800102B0` starts `stage_sounds.c`, after `Stage_set_cardon_forest_sound_ids`, where splat placed it; nothing before it in that file
   carries rodata, so this is harmless. Defining it in C is now possible (it is the first thing in its file's
   `.rodata`).

**Proof that a boundary is right:** decompile one 4 mod 8 table function of the file and run `make check`; a wrong
`.rodata` boundary shows as a table 4 bytes off at once. Done once for `Weapon_select_normal_attack_animation` (`actor_actions.c`, table at
`0x80010c74`, 4 mod 8) with a near-match (four register fields off, same size): the rebuilt EXE differed from the
original in those four bytes only, so the table and all `.rodata` were at the right addresses. The text cuts cannot be
proven this way (byte-neutral).

`game_envelope.c` (`Scene_step_flutter_takeoff`, table at 0x800114a0, 0 mod 8) has no such limit; nor has LOGO (`-G0`, source
order, one table at 0x80010000).

Known display issue (unfixed): `tools/diff.py` can report one differing line for a jump-table function that matches in
the linked EXE (the default-label branch shows as an offset from a `.L` label on the expected side and a local label on
ours). `make check` is the truth for tables.

## Per-function loop with migration

`tools/decompile.py func_X --write` feeds m2c the function's own `.s` (tables and strings inside) plus the
`INCLUDE_RODATA` files and `*.rodata.s` that define a symbol it uses. After the C compiles, `ninja && tools/diff.py`.
`tools/diff.py` cannot see `.rodata` layout: it compares one function at a time in the unlinked objects, and relocations by
symbol, so padding or a size change in `.rodata` moves nothing it looks at. A table that lands 4 bytes off is a `.rodata`
size/address drift in `game.c.o`; every later function can still report `MATCH` while the linked EXE has wrong addresses or
bytes. `make check` (or objdiff's section view) is the check for that. **After any function that carries rodata (jump
table, string, const data) becomes C, `make check` must pass before the commit.** Check the function's table address
against the rules above before spending time on it.

## Overlays (`src/ovl/<id>/text.c`, `text_<vram>.c`)

An overlay payload is `[id word][.rodata of its objects: jump tables and a few consts][.text][data tail]`. Until m7-ovljtbl the whole
head was raw data, so a C `switch` table (cc1's own `.rodata`) was a second copy and shifted the text. Now the same T8 mechanism as
main applies, generated by `tools/gen_ovl_yaml.py` (never hand-edit the yamls):

- `plan_rodata` finds the jump tables in the payload, the function starts, and the parity runs of the tables (address mod 8). A table is
  recognised from its dispatch, not from where its address is formed (cc1 hoists the base out of a loop, st17 `func_80105A0C` dispatches 19
  instructions after it): `table_dispatches` runs a forward dataflow over the code (joined at branch targets, a call clobbers the
  caller-saved registers) that follows a head address (`lui` + `addiu`/`ori`), with an index added (`addu`), through the indexed `lw` to the
  `jr` that is not `$ra`; the entries of a recognised table are successors of its `jr` (a switch nested in a case, with its base hoisted before the
  outer dispatch, is found). A table that is only read for `jalr` (callbacks, whatever its entries hold), or loaded but never jumped through,
  is not a switch table. The result equals splat's `jtbl_` labels in all 44 units (`tests/test_gen_ovl_yaml.py`, synthetic cases). The
  owner of a table is the function with its `jr`. The unit keeps the three-part layout, and the generator prints why on stderr, when a table
  cannot be given to one function with its layout preserved: dispatched from two functions (cc1 would emit it once per function), or a
  first entry outside the dispatching function (doubtful function boundaries). The head keeps the id word and everything before the
  first table; from there to the entry is the `.rodata` of the text segment, with `migrate_rodata_to_functions: True`, so splat gives each
  table to the function that uses it (`asm/us/ovl/<id>/nonmatchings/<file>/<func>.s`, table under `.section .rodata`).
- cc1 aligns a table to 8 within its own object, so a table at the other parity needs another object: the text segment is split into
  `text.c` + `text_<VRAM of the cut function>.c`, one `.rodata` + `c` subsegment pair each; a file starts at the function that owns the first
  table of a parity run. Linker `SUBALIGN(4)` lets an object start at 4 mod 8. Example st0b: 5 files (`text`, `scene_and_near_actors`,
  `effects_and_shots`, `lake_encounter`, `stage_start_step`); the largest, st06, has 19.
- Units that keep the old three-part layout (no table to place): st18 and the 12 SHL overlays (no jump table in their heads). No overlay
  is left with the old layout for a reason that blocks a `switch` function. st1b and st0c had the same reason (code in the head) and were
  split in m7-headers14 / m7-headers15: the head holds functions before the entry in the resident table, straight after the last
  table, so the code start is not the entry. `CODE_BEFORE_ENTRY` in `tools/gen_ovl_yaml.py` gives it (`{"st1b": 0x21C, "st0c": 0x12C}`);
  the rest follows the usual plan (head = the id word, `.rodata` from 0x4). st1b: eight functions 0x21c..0x7a8 (the entry 0x7a8 is the
  ninth), 8 files `flutter_story_scenes` .. `route_tiles_refill`. st0c: four functions 0x12c, 0x168, 0x8fc, 0xa40 (to the entry 0xbb0), tables 0x4..0x12c,
  4 files (`subgate_scene_and_near_actors`, `turning_and_leashed_actors`, `route_and_facing_actors`, `hold_marker`). The head functions are `INCLUDE_ASM` lines in the first file before the
  entry function; `tools/split_ovl_text.py` writes them from splat's stub (any function the stub of a file has and the file lacks is
  added as an `INCLUDE_ASM` before the function that follows it in the stub, C functions stay; `--check` fails while one is missing; the
  data segment's `word.text` refs name them and the link fails on `func_...` without them); the payloads stay byte-identical. Workflow:
  `gen_ovl_yaml.py --unit ID`, `split_ovl_text.py --unit ID`, `configure.py --force-splat`, `make expected`, `ninja`, `absrefs.py --update`. Their abs refs are newly scanned code, so the census rows grew
  (st1b 22 -> 34 sites, st0c 54 -> 70, in `config/shift_acknowledged.us.yaml`).
- A const referenced by several functions is not migrated: its `INCLUDE_RODATA` line must stay in the C file of the first object that
  references it (`tools/split_ovl_text.py` placed 47 of them). splat reruns only when the yaml or inputs change; after editing C use
  `configure.py --force-splat` if the `D_*.s` files are missing.
- `tools/split_ovl_text.py` is the one-off that cut the existing `text.c` files along the yaml (idempotent; units already split are
  skipped; a unit whose yaml gained a file since, because the generator found another parity transition, has the missing file cut out of
  the file before it). Every cut first removes the `INCLUDE_RODATA` lines of the file it cuts and puts them back from splat's stubs, so each
  blob is in exactly one file under that file's folder; `--check` fails on a duplicated, stale-path or foreign include. Each later file repeats the declarations that precede it and gets prototypes of the C functions of the earlier files (the PC
  build refuses implicit declarations).
- Per-function loop: as in main. The jump-table function in a `text_<vram>.c` becomes C and its table is cc1's `.rodata` of that file at
  the original address; `make check` is the proof. Empty `case` labels matter: cc1 sizes the table from the highest label (st1a
  `func_80117BCC` needs `case 2: case 5: break;` to get its 6-entry table). The shift census (`config/shift_acknowledged.us.yaml`)
  is per object, so splitting a file needs `tools/absrefs.py --update` (total unchanged).


# Compiler configuration (gate D1)

## Current settings (moved from CLAUDE.md, 2026-10-10)

Same cc1, unsigned char and aspsx 2.56 in every unit (one file, `src/main/model_jointed_unflagged.c`, has aspsx 2.34: the thirtieth amendment, 2026-12-03). `-G`: main **32 (provisional; 64 not ruled out)**, except
`src/main/game_80017618.c`, `src/main/game_800155A4.c`, `src/main/pool_alloc.c`, `src/main/nearobj_table.c`, `src/main/game_8003545C.c`, `src/main/game_8005ECE0.c` `src/main/game_8003B5B4.c`, `src/main/game_8002C794.c`, `src/main/game_8002037C.c`, `src/main/game_8001FE38.c`, `src/main/game_80031618.c`, `src/main/game_80013FB8.c`, `src/main/game_80063058.c`, `src/main/game_80014394.c` and `src/main/game_8001DDE4.c` (the loader file's tail after the `-G32` block `src/main/game_8001DD88.c`), per-file **`-G0`** overrides (`files:` in `config/compilers.yaml`,
D1 amendments 2026-09-30, 2026-10-02, 2026-10-11 (twice), 2026-10-12, 2026-10-14, 2026-10-18, 2026-10-19 (the tenth amendment), 2026-10-21 (the eleventh), 2026-10-25 (the twelfth), 2026-10-26 (the thirteenth), 2026-10-27 (the fourteenth) and 2026-10-28 (the fifteenth and the sixteenth; a seventeenth, an eighteenth and a nineteenth were measured, not adopted), 2026-11-02 (the twentieth), 2026-11-04 (the twenty-first) , 2026-11-10 (the twenty-second), 2026-11-11 (the twenty-third, twenty-fourth and twenty-fifth), 2026-11-18 (the twenty-sixth), 2026-11-19 (the twenty-seventh, user 2026-11-19), 2026-11-27 (the twenty-eighth, `game_800485E4.c`, user 2026-11-27 mainq1 Q1), 2026-12-02 (the twenty-ninth, `game_800203A8.c`, user 2026-12-02 FP8-Q2 (b)), 2026-12-04 (the thirty-first, `game_8002E3D0.c`, user OF6-Q1) and 2026-12-15 (`game.c`, BOOTG-Q1 (a)); resolve a file's settings with `configure.unit_compiler(compilers, unit, source)`, never the unit's `g`
or `opt`; a `files:` entry may also set `opt`, cc1 flags replacing the unit's `-O2`);
overlays and LOGO 0. One file sets `opt`: `src/logo/main_80011940.c` (LOGO's `func_80011940` alone) is built
with `-O2 -fno-expensive-optimizations` (D1 amendment 2026-11-02, the twentieth, user); the rest of LOGO stays at `-O2`. maspsx must be given the same `-G` explicitly (it defaults to 0 and does not inherit
cc1's); the final `as` is always `-G0`. In the pipeline, `<g>` is that value (main 32, overlays/LOGO 0).
`make setup` also applies our maspsx patch (`tools/maspsx-patches/`; small `.extern` objects go
gp-relative; `make maspsx-patch` alone).
(The pipeline itself is written out below.)


Decided by the user on 2026-09-28 at the end of M2. This page records the decision and the evidence
behind it. The experiment harness is `tools/compiler_matrix.py`, the corpus is
`tools/compiler_corpus/`, and the machine-readable form of the decision is `config/compilers.yaml`.
Per `docs/legal.md` this page holds only addresses, sizes, counts and prose.

Each evidence section separates what was **measured** (a compile-and-compare result, or a count over
the binaries) from the **interpretation** we draw from it.

## 1. Result

| Unit | cc1 | char | aspsx | -G |
|---|---|---|---|---|
| main (`ROCK_NEO.EXE`) | 2.7.2-psx | unsigned | 2.56; `src/main/model_jointed_unflagged.c` 2.34 | **32, provisional** (64 is not ruled out); `src/main/game_80017618.c`, `src/main/game_800155A4.c`, `src/main/pool_alloc.c`, `src/main/nearobj_table.c`, `src/main/game_8003545C.c`, `src/main/game_8005ECE0.c` `src/main/game_8003B5B4.c`, `src/main/game_8002C794.c`, `src/main/game_8002037C.c`, `src/main/game_8001FE38.c`, `src/main/game_80031618.c` and `src/main/game_8001DDE4.c` **0**; `src/main/game_8001DD88.c` (the 92-byte block cut out of the loader file) is **32**, the unit's value (amendments 2026-09-30, 2026-10-02, 2026-10-11 (twice), 2026-10-12, 2026-10-14, 2026-10-18 (twice), 2026-10-19, 2026-10-21, 2026-10-25 and 2026-10-26, "-G for the main EXE") |
| overlays (stage, SHL, SUPPORT) | 2.7.2-psx | unsigned | 2.56 | 0 |
| logo (`SLUS_006.03`) | 2.7.2-psx | unsigned | 2.56 | 0; `src/logo/main_80011940.c` has `opt` `-O2 -fno-expensive-optimizations` (twentieth amendment, 2026-11-02) |

Every unit uses `-O2` (one LOGO file excepted, see the table), the base flags of `docs/PLAN.md` §1.5, maspsx `--expand-div`, and a final
assembler at `-G0`. The pipeline for one unit (`<g>` from the table; maspsx gets the same `-G`
because it sets its small-data limit from it):

```
$CPP -undef -nostdinc -Iinclude -DVERSION_US
 | bin/gcc-2.7.2-psx/cc1 -O2 -G<g> -funsigned-char -quiet -mcpu=3000 -fpeephole -ffunction-cse
     -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff
 | .venv/bin/python tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G<g>
 | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0
```

`$CPP` is `configure.CPP`: `mipsel-linux-gnu-cpp` when installed, else the host `cpp-12`, or `MML_CPP` when set.
Under `-undef -nostdinc` the preprocessor's output does not depend on its target. Ubuntu 26.04 ships no MIPS cpp,
and on this machine `make check` passed with `cpp-12` (2026-11-01).

### Matrix outcome

The corpus has 24 functions (10 main, 6 overlay, 8 LOGO); the matrix has 224 candidate configurations
(4 cc1 × 4 aspsx × 7 main-`-G` values × 2 char modes), 2,688 compiled cells. The overlay and LOGO
entries have a fixed `-G`, so they contribute the same verdict to every candidate `-G`. Full run, four
jobs: about 45 seconds.

- **24/24 for 12 configurations:** cc1 2.7.2-psx, unsigned char, aspsx {2.56, 2.67, 2.77} × main-`-G`
  {16, 24, 32, 64}. The decision rule (adopt the leader if it matches at least 90%) is met with 100%.
- **23/24 for six:** the same cc1, char and aspsx trio at `-G` 4 or 8. Only `Actor_test_pool_room` fails
  there.
- **21/24 for fifteen:** unsigned char at `-G0` (three aspsx versions), and signed char at
  `-G` 16–64 (three aspsx versions × four values). Signed char loses the three entries that separate
  char signedness; `-G0` loses the three entries that need `-G` >= 4 or >= 16 (§2, main `-G`).
- **20/24 for six:** signed char at `-G` 4 or 8.
- The best other cc1 is 2.6.3-psx at 18/24 (unsigned char, any `-G` above 0, any aspsx above 2.34);
  2.7.2-cdk reaches 7/24 and 2.8.1-psx 5/24 (9/24 and 6/24 before the extern redeclaration in §4:
  two entries whose old declarations only fitted a `-G0` build now count against them). Aspsx 2.34
  reaches 6/24 with the leading cc1.

The choices below break the 12-way tie. Aspsx 2.56 over 2.67/2.77 comes from evidence outside the
corpus (§2, aspsx). `-G` 32 is the smallest surviving value (§2, "-G for the main EXE").

## 2. Evidence per axis

All "fails/passes" below hold the other axes at the chosen configuration (aspsx 2.56, `-G` 32 for
main, unsigned char) and vary one axis.

### cc1

- *Measured.* 2.7.2-psx matches all 24 entries. Entries that exclude each alternative:

  | Alternative | main (of 10) | overlays (of 6) | logo (of 8) |
  |---|---|---|---|
  | 2.6.3-psx | `func_800310cc`, `func_80030cf0`, `Actor_test_pool_room` | `func_80106218`, `func_801d8e84` | `func_80012094` |
  | 2.7.2-cdk | `func_8005ece0`, `func_8001fde4`, `func_8001dee4`, `func_8005d528`, `Actor_test_pool_room` | 5 of 6 (all but `func_800d91fc`) | 7 of 8 (all but `func_80010ac4`) |
  | 2.8.1-psx | `func_8005ece0`, `func_8001fde4`, `func_8001dee4`, `func_8005d528`, `Actor_test_pool_room` | all 6 | all 8 |

  Each of the three alternatives is excluded by at least one entry in each unit, so no unit needs a
  cc1 override. `func_8001fde4` (against 2.7.2-cdk) and `func_8005d528` (against 2.7.2-cdk and
  2.8.1-psx) count here too: no declaration model the binary allows makes them pass under those
  compilers (§4, "Extern redeclaration").
- *Interpretation.* All three units were built with the same compiler build. 2.6.3-psx is the closest
  competitor: it passes most entries but fails a signed-division entry in main and in an overlay, a
  many-argument entry, a jump-table entry, and one LOGO comparison chain.

### Char signedness

- *Measured.* One entry per unit matches only under unsigned char: `func_8005d528` (main),
  `func_8010a49c` (stage overlay st03) and `func_800118cc` (LOGO). Every other entry is indifferent.
- *Interpretation.* Plain `char` is unsigned in all three units. Each entry declares its mode
  argument or globals as plain `char` on purpose; the harness passes an explicit `-funsigned-char` or
  `-fsigned-char`, since the compiler's default is already unsigned.

### aspsx

- *Measured, 2.34.* Excluded: 18 of 24 entries fail under it (6 of 10 main, 5 of 6 overlay, 7 of 8
  LOGO). maspsx models versions before 2.50 as expanding constant loads, which changes word counts.
- *Measured, 2.56 vs 2.67 vs 2.77.* A tie: every corpus entry that matches under one matches under
  all three. The one place the corpus could separate them would be `Actor_test_pool_room` declared as a
  `.comm` object (it then matches only under 2.77), but the binary does not say which linkage the
  original had, so that variant is recorded as an unscored note (§3).
- *Measured, the main-EXE site at 0x8003545c* (a 0x84-byte function). It compares an unsigned value
  with a small negative constant by loading the constant through the assembler's reserved temporary
  register. maspsx models this as behaviour of aspsx before 2.60: the compiler itself never uses that
  register, and the constant fits an immediate, so a later aspsx would not emit it. It is the only such
  site found in the main `.text`, and none was found in any overlay (the scan checked both forms of the
  idiom in all 44 payloads). **That function is not in the corpus:** five source rewrites all failed to
  match (0 of 96 configurations), so it gives no matrix score. The evidence is the shape of the target
  code, not a match.
- *Interpretation.* Aspsx 2.56 is the only one of the three tied versions that produces that site,
  so 2.56 is chosen. Supporting context, not proof: every Psy-Q library that resolves a version is
  4.0 (`docs/psyq.md`), and the Mega Man X4 decompilation, which this project's toolchain follows, also
  uses 2.56 (`docs/PLAN.md`). The choice also implies that `Actor_test_pool_room`'s histogram buffer was not a
  `.comm` object, since only aspsx 2.77 matches that linkage.

### -G for the main EXE

- *Measured, 0/4/8 are out.* `Actor_test_pool_room` reaches a 16-byte buffer through the global pointer; it
  fails at `-G` 0, 4 and 8 and matches at 16, 24, 32 and 64. `-G0` additionally fails `func_8001ddc0`
  and `func_8001fde4` (small objects reached through the global pointer), three failures in all. Both
  of the linkage models the binary allows for `Actor_test_pool_room` give the same answer on this axis.
- *Measured, 16 and 24 are out.* Two spans of 32 bytes in `.sdata`, each a **minimum extent** (the
  declaration that contains it may be larger, which would only strengthen the bound):
  - 0x80097cd4: an initialized span read as eight consecutive words through one address-take, which
    fits the libgte matrix-set pair (a `MATRIX` is 32 bytes). Its initializer is the unit matrix.
  - 0x80097a08: a 31-character NUL-terminated string (32 bytes with the terminator). The next
    independently referenced address is 0x80097a28; that does not establish the boundary of the
    containing declaration.

  cc1 decides placement of initialized data by `size <= G` (checked with the pinned 2.7.2-psx: a
  32-byte initialized `MATRIX` goes to `.sdata` at G32 and to `.data` at G16; a 29-byte string literal
  goes to `.rdata` at G16/24 and `.sdata` at G32/64). So anything of at least 32 bytes in `.sdata`
  proves G >= 32. Neither span depends on the `MATRIX` at 0x8009857c, whose real size has no evidence.
- *Measured, why 32 and not more.* The global pointer equals the start of `.sdata` (0x80097864);
  the highest byte reached through it in game code is 0x80098b6c, and a large object starts at
  0x80098b70. 32 is the smallest value consistent with every observation.
- *Not ruled out: 64.* No upper bound was found. An upper bound needs an object outside small data
  with a provable **maximum** size of 33–64 bytes; being in ordinary storage only proves "size > G".
  Searched, with nothing found: every NUL-terminated string of 33–64 bytes in the data range (all
  either fixed-stride table entries or library data); constant-address arguments to typed library
  calls outside the window (`DRAWENV`/`DISPENV` at 0x800c0c5c, whose container is at least 112 bytes,
  and others, all minimums); statically allocated libgpu primitives (one 32-element array of 36-byte
  primitives at 0x800991d8, so 1,152 bytes); neighbouring address-takes 33–64 bytes apart (each is
  also consistent with an element of a larger array); and the first object at or after 0x80098b70
  (copied in 0x100-byte pieces to at least +0x300). The scan covered game code, library code (for
  exclusion) and the 44 overlay payloads (as weak corroboration only).
- *Interpretation and what would settle it.* The way the small data groups by accessing code, and
  the division of the window into `.sdata`, `.sbss` and common storage, are hypotheses (link order,
  allocation order); none was used as a premise for the bound. Only units that define small data are
  bracketed: many objects in the upper window are reached by absolute address from other units, which
  fits `extern` with an incomplete type, a member of a larger object, or a `-G0` unit (§4). Decompilation
  should confirm the value. One observation settles it: a 33–64-byte object whose extent is provably
  bounded (a whole-object copy of known length, a typed API length, or a complete index walk) either
  in small data (then G >= its size) or outside it (then G < its size).
- *How it will be settled, and the tool that watches.* The value stays at 32 (the smallest consistent one) until
  decompiled code separates 32 from 64. `tools/gprobe.py` is the tripwire: every main C file (but `game_80017618.c`, which has its own `-G`) is compiled a second
  time at `-G64` (cc1 and maspsx, the unit's own pipeline; ninja target `gprobe`, objects in
  `build/us/gprobe/`) and compared with the `-G32` object, for each MATCHING function (code bytes, relocations)
  each data symbol the file defines (the section it lands in, its size: a 33-64-byte initialized object moves
  `.data` to `.sdata` at `-G64` even when no code changes) and each allocated data section of the object (size,
  contents, relocations: this sees data that has no symbol, e.g. a 40-byte string literal that is `.rodata` at
  `-G32` and `.sdata` at `-G64` while the function using it is identical). `make check` runs it, and a
  difference **fails** it: a
  function that matches at `-G32` while its `-G64` compile differs proves the true `-G` is below 64, and the
  object it touches bounds it. Whoever settles it records the evidence here, changes `g` in
  `config/compilers.yaml` if needed and lists the function, symbol or section (`<unit>:<section>`, e.g. `main/game:.sdata`; a moved symbol
  also moves its sections, so both) under `g_probe_acknowledged` there (name and a one-line note) so `make check` passes again. The other direction: `.venv/bin/python tools/diff.py <func> -G 64`
  compiles the function's file at another `-G` into a scratch object (no build touched) and diffs it against the
  original, for a main function that will not match at 32.

- *Measured with the main memory viewer in C (m7-structural1).* Its 45-byte byte-row format, including the
  terminating NUL, is at `0x80010040` in the original and in the byte-identical `-G32` build. At `-G64`,
  it moves from `.rodata` to `.sdata`: `game.c.o`'s `.rodata` shrinks from 116 to 68 bytes and `.sdata`
  grows from 0 to 45 bytes. The viewer's format relocation and three other functions' jump-table address
  instructions change. This bounds the original `-G` for this unit below 45 and supports retaining `-G32`.

- *D1 amendment, 2026-09-30: `src/main/game_80017618.c` is compiled at `-G0`, the rest of main stays `-G32`
  (provisional).* Decided by the user. Evidence, all measured on the binary and the current C:
  - Of the file's 139 functions only 2 (`Load_read_stream_halfword`, `Load_copy_halfword`) use `$gp` at all; 71 of the other 137 reach
    globals inside the small-data window (0x80097864 up to about 0x80098B70, where `$gp`-relative accesses elsewhere
    land) by absolute `%hi/%lo` address. Objects that small are `$gp`-relative at `-G32`, so a file whose code reaches
    them absolutely was compiled with a smaller limit (or declares them in a way that keeps them out of small data,
    which the incomplete-array form does only for a single access, below).
  - Four entries of `docs/hard.md` in this file match only at `-G0`: `func_8001A008`, `Sound_queue_command_at`,
    `func_8001D440` (now `Cd_enqueue_6`) and `func_8001D854` (`tools/diff.py <func> -G 0`: MATCH with the C given there; at `-G32` and
    `-G64` the same C makes the scalar globals `$gp`-relative, and the incomplete-array workaround builds the
    address once where the original builds it per access). These four were later removed from `docs/hard.md`: they
    are recovered at `-G0` (MATCHING), and their C is now in `src/main/game_80017618.c`.
  - The file's existing MATCHING C still matches at `-G0` (`tools/diff.py` for each function; `Memory_copy_words` shows
    one line of branch-target display, a local label against a relocation in the unlinked objects, and its linked
    bytes are identical: `make check`).
  - The CD request queue, the readers and the chunk dispatcher (`docs/boot-flow.md` sections 3 and 4) live in this
    file and are read-modify-write on those globals, which the incomplete-array extern trick cannot match at `-G32`.
    The M4 exit needs the loader MATCHING.
  - Mechanism: `config/compilers.yaml`, `units.main.files: {src/main/game_80017618.c: {g: 0}}`. One resolver,
    `configure.unit_compiler(compilers, unit, source)`, returns the file's settings (`g`, `opt`, `absolute_externs` and `aspsx` may be overridden; `aspsx` is used by `model_jointed_unflagged.c` since 2026-12-03, the thirtieth; `opt` is used by one LOGO file since 2026-11-02, see the twentieth amendment; `absolute_externs` by `game.c` since 2026-11-04, the twenty-first (two more symbols since 2026-11-11, the twenty-fourth and twenty-fifth, plus `Title_task_rec` since 2026-12-15 under BOOTG-Q1 (a)), `game_80043F34.c` since 2026-11-10, the twenty-second, `game_8002D004.c` since 2026-11-11, the twenty-third, `game_8001DD88.c` since 2026-11-18, the twenty-sixth, and `game_80063BA8.c` since 2026-11-19, the twenty-seventh, and `game_800203A8.c` since 2026-11-20 for `Debug_text_page_shown` and `Debug_text_queue_end` under Q35, `game_800485E4.c` since 2026-11-27 for `D_80098934`, the twenty-eighth, `game_800203A8.c` since 2026-12-02 also for `Map_tile_queue_count`, the twenty-ninth, and `game_8002E3D0.c` since 2026-12-04 for `Pool_player_in_use`, the thirty-first); the
    build rules (cc1 and maspsx both `-G0`, no `-DMASPSX_INCLUDE_ASM_HACK`), `tools/diff.py` (`-G N` still
    overrides), `tools/decompile.py`, `tools/m2ctx.py`, `tools/permute.py`, `tools/next.py`, `tools/progress.py` and
    `tools/gprobe.py` all take the file's `-G` from it. A file with its own `-G` is fixed, not provisional: the `-G`
    tripwire does not probe it (its summary line names it). `opt` (a string of cc1 flags, the `-O` level included, e.g.
    `"-O2 -fno-expensive-optimizations"`) replaces the unit's in the same way: `configure.cc_stages` splits it into words,
    the ninja rule is named after the file's settings, and a file with only `opt` is still provisional (its `-G64` twin
    is probed with that `opt`). One file sets `opt`: `src/logo/main_80011940.c` (twentieth amendment, 2026-11-02).
  - Open: the file probably ends with a different original `-G32` file (the two `$gp` users are at its end). Not split
    now; those functions stay `INCLUDE_ASM` (an explicit `%gp_rel` in assembler is fine at `-G0`). Revisit when the
    tail is decompiled.

- *D1 amendment, 2026-10-02: `src/main/game_800155A4.c` is also compiled at `-G0`, the rest of main stays `-G32`
  (provisional).* Decided by the user ("adopt (a) only") after the `d1trial` measurement. Evidence, measured on the
  binary and the C:
  - The file has no `$gp` reference at all and 18 zone-absolute ones (globals inside the small-data window reached by
    `%hi/%lo`), the same arrangement as the loader file.
  - Of the 9 functions tried, 8 match at `-G0` with plain scalar externs; none of the 7 that use zone globals matches at
    `-G32` (4 to 26 differing lines, with or without the incomplete-array form). The four object-loop siblings
    (`Actor_step_pool_20`, `Actor_step_pool_40`, `Actor_step_pool_10`, `Actor_step_pool_C0`) are the clearest case: the original reloads the
    global at every access, and the incomplete-array form builds the address once.
  - The file's two existing incomplete-array hacks (`Fade_timer[]` in `Game_advance_step_after_fade`/`Game_advance_stage_change_after_fade`) become plain
    scalar externs and still match.
  - Mechanism: `units.main.files: {src/main/game_800155A4.c: {g: 0}}`, no code change (`configure.unit_compiler`); the
    `-G` tripwire names the file as "own -G, not probed" next to the loader file.
  - **Not adopted** (own `-G0` file only when someone is about to decompile there): the tails of
    `game_8001F23C.c` (cut window 0x8002831c..0x80028de0) and `game.c` (0x80012fa4..0x800131fc), the Z runs of
    `game_800485E4.c` (cut 2026-10-14, see the seventh amendment). A per-file `-G0` for a file that contains `$gp` functions is not a candidate: the `$gp`
    functions fail at `-G0`.
  - Open: some "absolute" objects must be `-G`-independent (large or unsized in the source), so main-wide `-G` stays
    "32 provisional, 0 for the Z blocks" and not a settled map; the exact cut positions of the tails; `Island_map_reset`
    (`$gp` and absolute word in one function) and the `func_8005C2xx` setters are not explained by a flag.

- *D1 amendment, 2026-10-11: `src/main/pool_alloc.c` (the four pool allocators `func_80031418`, `Pool_take_class40_actor`, `Pool_take_class60_actor`
  and `Pool_take_child_effect_slot`, 0x80031418..0x80031618) is compiled at `-G0`, the rest of main stays `-G32` (provisional).* Approved by the
  user (the decision gate put to them after m7-userpath23), adopted in m7-userpath24. Evidence, measured on the binary and the C:
  - Each allocator reaches its in-use word (`Pool_class20_in_use`, `Pool_class40_in_use`, `Pool_class60_in_use`, `Pool_child_effect_in_use`) by `lui`/`lw` for the test
    word before the loop and again by `lui`/`lw`, `lui at`/`sw` for the update, where a scalar `extern u32` of a `-G32` file is
    `$gp`-relative (`%gp_rel`); the incomplete-array form builds the address once. All four stopped at that spot at `-G32` (26
    differing lines for `Pool_take_child_effect_slot`, 24 at `-G0` with the old C), and match at `-G0` (`make check` byte-identical).
  - The block is a clean cut: the four functions were the head of the tail of `src/main/game_8001F23C.c` (from 0x80031418 to the
    start of `actor_anim.c`); the cut is `pool_alloc.c` (0x80031418..0x80031618, `-G0`) and `game_80031618.c` (0x80031618..
    0x800320B8, `-G32` as before). The functions after the four have no `$gp` access at all (neither the original instructions of
    0x80031618..0x800320B8 nor the rebuilt object); the second file exists only to keep the approval's scope: the approved `-G0`
    covers the four allocators, the rest of the tail stays at the provisional `-G32` (it was not measured at `-G0`, and any wider
    `-G0` needs its own evidence and a decision). Two new files, not one, for that reason.
    `config/splat.us.main.yaml` has the two segment starts (0x21c18, 0x21e18); no rodata or data moved (the tail has none), and `game_8001F23C.c` keeps everything before 0x80031418. The tail's `extern` lines the moved
    functions need were copied into `game_80031618.c` (the four allocators' into the new `-G0` file); the PC lint's one
    `0x80000000` site moved with its function (`config/pc_lint_acknowledged.yaml`).
  - Mechanism: `units.main.files: {src/main/pool_alloc.c: {g: 0}}`, no code change; the `-G` tripwire lists the file as
    "own -G, not probed".
  - The register choice of the matching C came from the scheduler, not from `-G`: with raw `*(u32 *)(slot + 0x10)` stores the
    stores to the slot and the load of the in-use word stay in source order (cc1's alias test), and the local allocator then gives
    the loaded word `a0` and the shifted mask `v1`, the opposite of the original. Two stores through a struct type
    (`((PoolSlotHdr *)slot)->f10`, `->f78`) let the load move above them (observed: cc1 treats a store to a struct member and a
    plain global as independent, as `Math_steer_direction` in `docs/hard-ptrorder.md` also found) while the later raw stores keep the word store
    before them, which is the original's order and register choice.

- *D1 amendment, 2026-10-11 (fifth): `src/main/nearobj_table.c` (`Nearobj_append_single` and `Nearobj_append_pair`, 0x800341BC..0x8003450C) is compiled at
  `-G0`, the rest of main stays `-G32` (provisional).* Approved by the user (the gate put to them after m7-userpath24), adopted in
  m7-userpath25. Evidence, measured on the binary and the C:
  - Both functions read the near-object count `Nearobj_count` and the mask `Nearobj_slot_mask` by `lui`/`lw` (and `lui at`/`sw` for the count's store),
    where a scalar `extern s32` of a `-G32` file is `$gp`-relative and the `[]` form builds the address once. At `-G32` they stopped at 28
    and 80 differing lines; at `-G0` they match (`tools/diff.py`: MATCH for both; the permuter's two finds `k = *(u32 *)(f + 4); w4 = k;` and the
    loop step `bits <<= 1, k++` are in `docs/hard-ptrorder.md`).
  - The boundaries: the block starts at `Nearobj_append_single` and ends before `Nearobj_collide_pairs` (0x8003450C, exclusive; the userpath24 note's 0x80034510 was
    wrong). The two functions are adjacent, with no data between them. The neighbours cannot join the `-G0` file: `Math_steer_direction` (just before) has
    33 `$gp` word references and `Nearobj_collide_pairs` (just after) has 1, so at `-G0` they would stop matching. The cut is `nearobj_table.c` (-G0)
    and `game_8003450C.c` (the rest of the old `actor_anim.c` up to 0x80037534, `-G32` as before); `actor_anim.c` keeps everything before
    0x800341BC. `config/splat.us.main.yaml` has the two segment starts (0x249bc, 0x24d0c); no rodata or data moved (the tail has none of its own
    that sits between), the shift census entries of the old file were split by `tools/absrefs.py --update` (`config/shift_acknowledged.us.yaml`),
    and the shared declarations (`NearRec` and the near-object externs) moved to `include/nearobj.h`.
  - Mechanism: `units.main.files: {src/main/nearobj_table.c: {g: 0}}`, no code change; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-12 (sixth): `src/main/game_8003545C.c` (`Nearobj_slot_take`, `Nearobj_mask_clear`, `Nearobj_project_and_clear_vertices`, `func_800355F0`, `Player_start_hit_effect`, `func_800358E8`,
  0x8003545C..0x800358F0) is compiled at `-G0`, the rest of main stays `-G32` (provisional).* Approved by the user (the gate put to them after m7-userpath29),
  adopted in m7-userpath30. Evidence, measured on the binary and the C:
  - `Nearobj_mask_clear` (`Nearobj_slot_mask &= ~(0x80000000 >> n)`, 40 bytes) reads and writes the near-object mask by `lui`/`lw` and `lui at`/`sw`. At `-G32` a scalar `extern s32` is
    `$gp`-relative (32 bytes), the `[]` form shares one address register (36 bytes), a wide-struct extern is 36 too; at `-G0` the scalar compiles to the original's 40 bytes and
    the function is MATCHING (the shift needs no mask: `srlv` takes the low 5 bits, as the pool allocators' `(1u << 31) >> i`).
  - The boundaries: the block is every function between the two nearest neighbours that do use `$gp`. `Nearobj_pick_screen_centre` (just before, ends at 0x8003545C) has 2 `$gp` word
    references and `Nearobj_pick_nearest` (just after, from 0x800358F0) has 9, so neither can join; the six functions in between have none (`objdump` of the expected objects), so
    the cut costs them nothing, and no data or rodata sits between. `Nearobj_slot_take`, `func_800355F0` are asm, `func_80035508` and `Player_start_hit_effect` are FUNCTIONAL (built only on the PC side),
    `func_800358E8` is the empty function (identical at either `-G`). The cut is three files: `game_8003450C.c` (0x8003450C..0x8003545C: `Nearobj_collide_pairs`, `Nearobj_pair_collide`, `Nearobj_pick_screen_centre`, `-G32`),
    `game_8003545C.c` (the block, `-G0`) and `game_800358F0.c` (0x800358F0..0x80037534: the rest of the old file, `-G32`); a block in the middle of a file needs a new file on both sides,
    and the files keep the address name of their first function. `config/splat.us.main.yaml` has the segment starts 0x25c5c and 0x260f0 (no rodata or data moved), the shift-census
    entries were split by `tools/absrefs.py --update` (bss 18 + 6 + 42 = the old 66, data 4 + 4 + 6 = 14, sdata 2 + 0 + 2 = 4).
  - Mechanism: `units.main.files: {src/main/game_8003545C.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-14 (seventh): `src/main/game_8005ECE0.c` (`Start_select_main_step`..`Player_resume_sounds`, 38 functions, 0x8005ECE0..0x8006259C) is compiled at `-G0`, the rest of main
  stays `-G32` (provisional).* Approved by the user (put to them after m7-userpath33/34), adopted in m7-userpath34 r2. Evidence, measured on the binary and the C:
  - `Start_select_main_step` (the START screen's second step) reads the message-window flags `D_80098A58` by `lui`/`lw` (14 lines of its asm differ at `-G32`, where a scalar `extern s32` is
    `$gp`-relative), while the functions of the same file before it (`Map_stage_marker_draw`, 31 references, `Map_view_draw_cells`, 6) and `Island_map_reset` after it use `$gp` for the same kind
    of global: the original file was compiled as two units, and the split falls in the middle of ours.
  - The boundaries: `Map_view_draw_cells` (0x8005E144, the last function before with a `$gp` reference) and `Island_map_reset` (1 reference, with `Island_map_step` 2 and `Dbg_menu_step_special_weapon` 5 after
    it) cannot join. The block is every function from `Start_select_main_step` to `Player_resume_sounds`: none of the 38 has a `$gp` reference (`objdump` of the expected object), so the cut costs them
    nothing. `Map_draw_marker_frame`, `func_8005EBA4`..`Start_open_menu_screen` also have none and sit between `Map_view_draw_cells` and the block; they stay in the `-G32` file because nothing proves the
    original unit boundary is before `Start_select_main_step` (they are neutral at either `-G`, and can join the block when one of them needs it). The block has seven C functions
    (`Start_status_strip_draw` and `Start_strip_digits_draw` FUNCTIONAL, `Start_select_main_step` (MATCHING since the cut: its 14 differing lines were this boundary), `Start_reset_player_if_changed`, `Player_order_swap`, `func_80062368`, `Player_resume_sounds` MATCHING); the rest are asm.
  - The cut is three files: `game_800485E4.c` (0x800485E4..0x8005ECE0, `-G32`), `game_8005ECE0.c` (the block, `-G0`) and `game_8006259C.c` (0x8006259C..0x80064060, `-G32`), named by their
    first function. `config/splat.us.main.yaml` has the code starts 0x4f4e0 and 0x52d9c and the two `.rodata` starts 0x1a4c and 0x1b6c (the block owns the six jump tables
    `jtbl_8001124C`..`jtbl_8001134C`, 0x8001124C..0x8001136C; `jtbl_8001136C` goes with the tail), the shift-census entries were split by `tools/absrefs.py --update` (bss 269 + 68 + 76
    = 413, data 42 + 30 + 4 = 76, sdata 28 in the first; the old entry said 415 bss), and the three globals both halves read (`D_80098934`, `Moji_scenario_short_list`, `D_800B5320`) moved to `include/startscr.h`.
  - Mechanism: `units.main.files: {src/main/game_8005ECE0.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".
  - Unblocked by the cut (not converted here): the START-screen group `Start_choice_list_step`, `Start_confirm_return_to_title`, `Start_buster_screen_step`, `Start_down_menu_step`.
- *D1 amendment, 2026-10-18 (ninth): `src/main/game_8002C794.c` (`Shadow_queue_actor_unclamped`..`Stage_reset_low_work`, six functions, 0x8002C794..0x8002D004) is compiled at `-G0`, the rest of main
  stays `-G32` (provisional).* Approved by the user (the finding of m7-card-t9zl, put to them after it), adopted in m7-card-t9zm. Evidence, measured on the binary and the C:
  - The shadow-record queue (`Shadow_queue_actor_unclamped`, `Shadow_queue_actor`, `Shadow_queue_at_ground` append a 12-byte record, `Shadow_draw_queue` drains it into `Shadow_draw_queued_quad`) reads and writes the queue length
    `Shadow_queue_count` by `lui`/`lw` (`lui at`/`sw`) per access, three times in each appender, where a scalar `extern s32` of a `-G32` file is `$gp`-relative and the `[]` form keeps one address
    register (`Shadow_queue_at_ground`, the committed T9zl spelling with `QueueRec` fields: 49 differing lines, 236 bytes against 264, score 3227, at `-G32` and at `-G0` alike; its field-array respelling with
    the scalar count: 15 lines, 252 bytes against 264, score 375 at `-G32`, MATCH at `-G0`). `Stage_reset_low_work` (which clears the count and a second word) matches at `-G32` only with the `[]` form.
    (PC note, `m7-pcalias1 r1` / `m7-pcbounds1fix r1`: on PC, storing to a complete-type `extern` such as scalar `extern s32 Shadow_queue_count` lets `gcc-12`/`gcc-13` `sched2` reorder the store across an overlapping `PS1-layout` pointer access; for pointer-vs-decl overlap, an unsized `[]` view such as `extern s32 Shadow_queue_count_view[] __asm__("Shadow_queue_count")` clears `DECL_SIZE` and preserves source order. For two distinct `extern` names overlapping one region (decl-vs-decl), `[]` does not fix it: use one declared object covering the region or `PS1_P`/`ps1ram`—see `docs/pc-port.md`.)
  - Measured for every FUNCTIONAL function of `game_8001F23C.c` (`tools/diff.py FUNC -G N --nonmatching`, N = 0 and 32, 67 functions): the ones that change are the block's
    (`Shadow_queue_at_ground`: **only the field-array respelling with a plain scalar `Shadow_queue_count` matches at `-G0`; the committed T9zl `QueueRec` spelling is 49 lines at both settings**, see above;
    `Stage_reset_low_work`: MATCH at `-G0` with scalar externs) and four far from it (`Debug_clear_text_queue`, 0x8002037C, 44 bytes: MATCH in the real build at `-G0` (tenth amendment); `Pool_apply_flags` 141 to 129 lines, `func_8002F420` 83 to 71, `Pool_free_below_entry_area` 19 to 9: the figures of the T9zl sweep, taken in the `-G N` mode before a linked ELF was resolved, not re-measured;
    a re-run at the fix-round tip gives `Pool_apply_flags` 152 (`-G32`) / 148 (`-G0`), `func_8002F420` 94 / 99, `Pool_free_below_entry_area` 30 / 30 lines, so only `Debug_clear_text_queue` is a clear `-G0` gain, and
    in that mode the matching functions of the block show `i` lines of unresolved `%hi`/`%lo` names, not source differences), which stay at `-G32` here: a second block would need its own file on each
    side and its own approval.
  - The boundaries: none of the six functions (nor any function of 0x8002B000..0x80031418) has a `$gp` reference (`grep` of the asm), so the cut costs nothing. The block is the smallest
    contiguous range that holds `Shadow_queue_at_ground` with its siblings `Shadow_queue_actor_unclamped`, `Shadow_queue_actor`, `Shadow_draw_queue` (the same queue) and `Stage_reset_low_work` (matches at `-G0` with a plain extern);
    `Shadow_draw_queued_quad`, the drawer of a record, sits between them.
  - The cut is three files: `game_8001F23C.c` (up to 0x8002C794, `-G32`), `game_8002C794.c` (the block, `-G0`) and `game_8002D004.c` (0x8002D004..0x80031418, `-G32`, the rest of the original unit), named
    by their first function. `config/splat.us.main.yaml` has the code starts 0x1cf94 and 0x1d804 (no `.rodata` moved: the block and the tail have no rodata of their own; the jump tables are all earlier),
    the shift-census entries follow the move (bss 125 + 20 + 16 = 161, lui 3 in the tail), `FUNCTEST_DOUBLES` names `game_8002D004.c` for `func_80031198` and `Bearing_between_vec`, the comments of the moved
    functions' tests and headers name the new files, and `Effect_sprite_queue_count` is declared in both new files.
  - Mechanism: `units.main.files: {src/main/game_8002C794.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed". The commit is a clean move (`make check` byte-identical); the conversions follow in their own commits.

- *D1 amendment, 2026-10-18 (eighth): `src/main/game_8003B5B4.c` (`Stage_choice_setup` alone, 764 B, 0x8003B5B4..0x8003B8B0) is compiled at `-G0`, the rest of main stays `-G32` (provisional).* Approved by the user
  (2026-10-18), adopted in m7-userpath51. Evidence, measured on the binary and the C:
  - `Stage_choice_setup` (the stage 5 and 6 timers' set-up) reads the request bytes `Stage_downtown_setup_request` / `Stage_city_hall_setup_request`, the stage tags `Stage_downtown_level_tag`.. and the record table `D_8015C008` by `lui`/`lw` per access
    (the TARGET at `-G32` differs in 86 lines, at `-G0` in 82: the cut alone does not make it match, the C does the rest); the functions of the same file up to `Light_fixed_models` (3 `$gp` references) are the
    `-G32` unit. The 19 functions from `Light_bake_item_faces` to the end of the file have no `$gp` reference (`objdump` of the expected object): they are neutral at either `-G`, and the one that was measured
    (`Stage_choice_set`, 8 lines at `-G32`, 10 at `-G0`) fits `-G32` better, so the block is **the one function**, the smallest contiguous range; the others join it only when one of them needs `-G0`.
  - The cut is three files: `game_80037534.c` (0x80037534..0x8003B5B4, `-G32`), `game_8003B5B4.c` (the block, `-G0`) and `game_8003B8B0.c` (0x8003B8B0..0x8003BE40, `-G32`; `func_8003B8B0` and `Stage_apply_city_hall_level`),
    named by their first function. `config/splat.us.main.yaml` has the code starts 0x2bdb4 and 0x2c0b0; the two jump tables of the file (`jtbl_80010B30`, `jtbl_80010B50`) belong to functions before the
    block, so no `.rodata` start is added (the main link keeps 17 `.rodata` inputs). The shift-census entry was split by `tools/absrefs.py --update` (bss 229 + 4 = the old 233). The test list
    `tests/test_expected.py`, `tests/test_compilers_config.py` follow (24 main C files).
  - Mechanism: `units.main.files: {src/main/game_8003B5B4.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed". The functest of `Stage_choice_setup` (dropped in m7-q34type1, when the function matched with the request bytes as u8 scalars) kept its four callees as recording doubles
    (`FUNCTEST_DOUBLES`: `Stage_choice_get`, `Stage_choice_set` in `game_80037534.c`, `func_8003B8B0`, `Stage_apply_city_hall_level` in `game_8003B8B0.c`).
- *D1 amendment, 2026-10-19 (tenth): `src/main/game_8002037C.c` (`Debug_clear_text_queue` alone, 44 B, 0x8002037C..0x800203A8) is compiled at `-G0`, the rest of main stays `-G32` (provisional).* Approved by the user
  (2026-10-19, the second block of the T9zl sweep), adopted in m7-card-t9zn. Evidence, measured on the binary and the C:
  - Measured again on the current source, linked ELF resolved (`tools/diff.py FUNC -G N --nonmatching`, N = 0 and 32): `Debug_clear_text_queue` 6 lines (relocation-name `i` lines only, the instructions are equal) and the same size at `-G0`,
    7 lines and 32 bytes against 44 at `-G32` (the two byte stores `Debug_text_page` / `Debug_text_page_shown` are `$gp`-relative there); `Pool_apply_flags` 148 lines at `-G0` (same size, 1,304 B) against 152 (1,280 B) at `-G32`;
    `func_8002F420` 99 against 94 (1,124 B at `-G0`, 1,100 at `-G32`); `Pool_free_below_entry_area` 30 against 30 (640 B at `-G0`, 620 B at `-G32`). **Only `Debug_clear_text_queue` gains** (it is MATCHING in the real build, `make check`
    byte-identical); the other three do not turn MATCHING and do not reduce their lines, so no block is cut for them (the earlier "MATCH at `-G0`" for `Debug_clear_text_queue` came from `diff.py -G 0` without `--nonmatching`,
    which compares the assembly arm with itself: the figures above are the `--nonmatching` ones, and the real proof is the build).
  - The block is the one function (the smallest contiguous range). Its neighbours: `Debug_text_append` before it (`$gp` references in the unit before, none in the block) and `Debug_draw_text` after it (no `$gp` reference, jump table
    `jtbl_80010A10`).
  - The cut is four files with the ninth amendment's: `game_8001F23C.c` (0x8001F23C..0x8002037C, `-G32`), `game_8002037C.c` (the block, `-G0`), `game_800203A8.c` (0x800203A8..0x8002C794, `-G32`), then `game_8002C794.c` and
    `game_8002D004.c` as before. `config/splat.us.main.yaml` has the code starts 0x10b7c and 0x10ba8 and one new `.rodata` start, 0x1210 (`jtbl_80010A10`, the table of `Debug_draw_text`, up to 0x80010A94; the tables
    of `Stage_set_apple_market_sound_ids`, `Stage_set_downtown_entry_sound_id` and `Debug_text_append` and the blob `D_800102B0` stay in `game_8001F23C`'s `.rodata`); the shift-census entry was split by `tools/absrefs.py --update` (bss 85 + 40 = the old 125; the block has
    no site). `tests/test_expected.py` (28 main C files) and `tests/test_compilers_config.py` follow, `FUNCTEST_DOUBLES` names `game_800203A8.c` for `Debug_text_format_number`, `Mesh_draw_indexed_colours`, `Mesh_draw_sequential_colours`, `Model_split_quad` and
    `func_80024E94`, and the comments of the moved functions' tests name the new files.
  - Mechanism: `units.main.files: {src/main/game_8002037C.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed". `Debug_clear_text_queue` is MATCHING with plain `s8` scalars for `Debug_text_page` / `Debug_text_page_shown` and the array
    `Debug_text_queue`.

- *D1 amendment, 2026-10-21 (eleventh): `src/main/game_8001DD88.c` (`Load_read_stream_halfword` and `Load_copy_halfword`, 92 B, 0x8001DD88..0x8001DDE4) is compiled at the unit's `-G32`, cut out of the `-G0` loader file `game_80017618.c`
  (provisional with the main `-G`).* Approved by the user (2026-10-21, the second question of m7-swfix8), adopted in m7-swfix9. The block is the opposite of the earlier ones: a `-G32` island in a `-G0` file. Evidence, measured on the binary and the C:
  - The two functions read and write `Load_halfword_buf_lo` (a halfword) and `Load_halfword_buf_hi` (a byte) through `$gp` (`%gp_rel`), the only `$gp` references in the unit's code from 0x80017618 to 0x8001F23C. `Load_copy_halfword`'s C (`Load_halfword_buf_lo[0] = arg0[0]; Load_halfword_buf_hi = arg0[1]; return *(s16 *)Load_halfword_buf_lo;`, with `u8 Load_halfword_buf_lo[2]`)
    matches at `-G32` and `-G64` and not at `-G0` (lui/lh/sb against `$gp`-relative access); the globals are small data there.
  - The neighbours, `tools/diff.py FUNC -G N --nonmatching` at `-G0` against `-G32` (the INCLUDE_ASM ones compare the asm with itself and say nothing): `func_8001DCD0` before (FUNCTIONAL) 26 lines at both (180 B built against 184 B expected, both), no `$gp` reference, no gain; `Scene_start_transition` after (MATCHING, the transition starter) MATCH
    (160 B) at `-G0`, 24 lines and 112 B against 160 B at `-G32` (it needs `-G0`: the globals at 0x800C4C4x are outside the window and read by `lui`); `Scene_check_skip_request` MATCH at `-G0`, 7 lines at `-G32` (76 B against 88 B); `Scene_clear_spawned_actor_tracking` MATCH at `-G0`, 4 lines at `-G32` (40 B against 44 B). (The first draft of this entry gave other line counts; the review could not reproduce them, and these were re-measured on the final tree, 2026-10-21.) **The block stops at 0x8001DDE4** (the first function that needs `-G0`) **and starts at 0x8001DD88** (`func_8001DCD0` before it has nothing to gain).
  - The cut is three files in place of one: `game_80017618.c` (0x80017618..0x8001DD88, `-G0`, as before), `game_8001DD88.c` (the block, `-G32`, so no `files:` entry), `game_8001DDE4.c` (0x8001DDE4..0x8001F23C, `-G0`). `config/splat.us.main.yaml` has the two new code starts, 0xE588 and 0xE5E4 (no `.rodata` moves: the four jump tables of the unit,
    0x800101E4..0x800102B0, all belong to functions before the block); the shift census entry was split by `tools/absrefs.py --update` (bss 382 + 2 + 30 = the old 414). `tests/test_expected.py` (30 main C files) and `tests/test_compilers_config.py` follow; the comments of the moved functions' tests name the new file.
  - Result: `Load_copy_halfword` is MATCHING in the block (m7-swfix9); `Load_read_stream_halfword` (6 lines, score 475) is not yet: its stream-pointer load and store want two `%hi` computations (`docs/hard/hard-m7-swfix9.md`).
  - Mechanism: `units.main.files: {src/main/game_8001DDE4.c: {g: 0}}` (the block file takes the unit's `-G32`); the `-G` tripwire probes the block file and lists `game_8001DDE4.c` as "own -G, not probed".

- *D1 amendment, 2026-10-25 (twelfth): `src/main/game_8001FE38.c` (`Debug_text_append` alone, the debug-text formatter, 1,348 B, 0x8001FE38..0x8002037C) is compiled at `-G0`, cut out of `game_8001F23C.c`
  (provisional with the main `-G`).* Approved by the user (2026-10-25, the question of m7-lane6big9/10), adopted in m7-lane6big11. Evidence, measured on the binary and the C:
  - The asm reaches the cursor `Debug_text_queue_end` (a word) and the two debug switches `Debug_text_page`/`Debug_text_page_shown` (bytes), scalars inside the small-data window, by `lui`/`%lo` per access (stores through `$at`); at `-G32` cc1
    reaches them through `$gp`. The block ends where the `-G0` block `game_8002037C.c` (tenth amendment) starts; `Stage_set_cardon_forest_flutter_sound_ids` before it uses `$gp`.
  - Measured with `tools/diff.py func_8001FE38 --nonmatching` on the real build, the same FUNCTIONAL C: 172 differing lines, score 6,155, 1,180 B at `-G32` (in `game_8001F23C.c`); 132 lines, score 2,750, 1,308 B at `-G0`
    (in the block). Earlier measured on a -G0 compile with symbols compared by name: 5,798 -> 2,610.
  - The cut is `game_8001F23C.c` (0x8001F23C..0x8001FE38, `-G32`), `game_8001FE38.c` (the block, `-G0`), then `game_8002037C.c` and `game_800203A8.c` as before. `config/splat.us.main.yaml` has the code start 0x10638
    and one new `.rodata` start, 0x1140 (`jtbl_80010940` and `jtbl_80010988`, the function's two tables, up to 0x80010A10; the tables of `Stage_set_apple_market_sound_ids`, `Stage_set_downtown_entry_sound_id` and the blob `D_800102B0` stay in
    `game_8001F23C`'s `.rodata`). The shift census is unchanged (the block has no site). `tests/test_expected.py` (31 main C files) and `tests/test_compilers_config.py` follow.
  - Mechanism: `units.main.files: {src/main/game_8001FE38.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-26 (thirteenth): `src/main/game_80031618.c` (0x80031618..0x800320B8, the rest of the original `game_8001F23C` unit after the pool allocators) is compiled at `-G0`
  (provisional with the main `-G`).* Approved by the user (2026-10-26, the proposal of m7-mainfn1, `docs/hard/hard-m7-mainfn1.md`), adopted in m7-g0unit1. Evidence, measured on the binary and the C:
  - `Pool_defer_class20_free`, `Pool_defer_class40_free`, `Pool_defer_classC0_free` and `func_80031A4C` reach their globals by `lui`/`lw` per access (scalars of the gp window at -G32 go through `$gp`); with the same FUNCTIONAL C
    they MATCH at `-G0` and not at `-G32`. `Pool_take_classE0_object_at`, `Pool_defer_class60_free` and `Pool_defer_child_effect_free` fall to one differing line (figures: `docs/hard/hard-m7-swfix19.md`, "-G32 vs -G0").
  - No cut: the whole file moves to `-G0`; no extern of the unit changed its type (`make check` is green with the one config line).
  - Mechanism: `units.main.files: {src/main/game_80031618.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-27 (fourteenth): `src/main/game_80013FB8.c` (`Title_draw_backdrop` alone, the title backdrop, 988 B, 0x80013FB8..0x80014394) is compiled at `-G0`, cut out of `game.c`
  (provisional with the main `-G`).* Approved by the user (2026-10-27, the proposal of m7-lane6gap1, `docs/hard/hard-m7-lane6gap1.md`), adopted in m7-lane6cut1. Evidence, measured on the binary and the C:
  - The asm reads the display-buffer pointer `D_80098934` (one word, inside the small-data window) by an absolute `lui`/`lw` before each of its five `AddPrim`s. At `-G32` a scalar extern goes
    through `$gp` (13 differing lines) and a `[]` extern keeps its address in a saved register (36 lines, `docs/hard/hard-m7-lane6big16.md`); at `-G0` with a scalar extern it MATCHES (`tools/diff.py`).
  - The cut is `game.c` (0x80011C90..0x80013FB8, `-G32`), `game_80013FB8.c` (the block, `-G0`) and `game_80014394.c` (0x80014394..0x80014AC0, the rest of the original unit, `-G32`;
    its users of `D_80098934` keep the `[]` extern). `config/splat.us.main.yaml` has the code starts 0x47b8 and 0x4b94; no `.rodata` moves (the function has none). The shift census moves its
    4 acknowledged `abs-sym.bss` sites from `game.c` to `game_80014394.c` (`config/shift_acknowledged.us.yaml`). `tests/test_expected.py` and `tests/test_compilers_config.py` follow. No other
    function changes tier.
  - Mechanism: `units.main.files: {src/main/game_80013FB8.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-28 (fifteenth): `src/main/game_80063058.c` (the four cursor-menu steps of the debug menu: `Dbg_menu_step_normal_weapon`, `Dbg_menu_step_headgear`, `Dbg_menu_step_pad_layout`, `Dbg_menu_step_size_choice`, 0x80063058..0x80063BA8, 2,904 B) is compiled at `-G0`, cut out of `game_8006259C.c`.* Approved by the user (2026-10-28), adopted in m7-statefam1-r2. Evidence, measured on the binary and the C
  (`docs/hard/hard-m7-statefam1.md`): the four functions read scalar externs (`Debug_text_page`, `Player_headgear_setting` (0x800B531A), `Player_start_setting_flags` (0x800B531B), `D_800B5321` and `D_800B5323`) by an absolute `lui` pair, which at the main unit's `-G32` becomes `$gp`-relative.
  - The cut is `game_8006259C.c` (0x8006259C..0x80063058, `-G32`; `Dbg_menu_step_special_weapon` (FUNCTIONAL, ASM in the PS1 build) is its last function), `game_80063058.c` (the block, `-G0`) and `game_80063BA8.c` (0x80063BA8..0x80064060, the rest of
    the original unit, `-G32`). `config/splat.us.main.yaml` has the code starts 0x53858 and 0x543a8. The shift census gives each of the three objects its own acknowledged `abs-sym` counts
    (`config/shift_acknowledged.us.yaml`). `tests/test_expected.py` and `tests/test_compilers_config.py` follow. No MATCHING function moved into the -G0 file.
  - Mechanism: `units.main.files: {src/main/game_80063058.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".
- *D1 amendment, 2026-10-28 (sixteenth): `src/main/game_80014394.c` (`Title_draw_lower_quads`, the two-quad overlay, 120 B asm, and `Title_menu_tabs_draw`, the title menu's tab strip, still FUNCTIONAL; 0x80014394..0x80014AC0) is compiled at `-G0`.*
  Approved by the user (2026-10-28), adopted in m7-cut80014394-r1. Evidence, measured on the binary and the C (`docs/hard/hard-m7-mainuntried3.md`, `docs/hard/hard-m7-devsweep2.md`):
  - `Title_draw_lower_quads` reads the display-buffer pointer `D_80098934` by an absolute `lui`/`lw` before each of its two `AddPrim`s. At `-G32` every device-free form is 27 lines off (a scalar goes through `$gp`, a `[]`
    extern keeps its address in a saved register); at `-G0` with a scalar extern it MATCHES (`tools/diff.py`).
  - `Title_menu_tabs_draw` (FUNCTIONAL) is closer at `-G0` too: 25 differing lines, score 1115, against 51 lines, score 2550 at `-G32`; so the whole file moves, no split (the rest of the original unit after the
    fourteenth amendment's `game_80013FB8.c`). The shift census needs no change (the file's 4 `abs-sym.bss` sites stay as acknowledged). `tests/test_expected.py` and `tests/test_compilers_config.py` follow.
  - Mechanism: `units.main.files: {src/main/game_80014394.c: {g: 0}}`; the `-G` tripwire lists the file as "own -G, not probed".

- *D1 amendment, 2026-10-28 (seventeenth): measured, not adopted.* The user approved "measure first, keep only on a gain" for `-G0` + `-O2 -fno-expensive-optimizations` on `func_8001C95C` (the loader's CD supervisor, now `Cd_supervise`) in a file of its own (`game_8001C95C.c`, the rest of the tail in `game_8001CAAC.c`). m7-d1lane1-r1 adopted it; review r1 refused the scalar `extern u8 Cd_result;` the match needed (the object is an 8-byte array: a scalar extern for it is UB, ruling 2026-10-28), and r2 found no device-free array form: the best is 6 lines off in r1's convention (332 B against 336 B); the only score-0 permuter result parks a constant in a local (a device). So the cut gained nothing and was undone (`398f65c05`): `game_80017618.c` again holds the whole loader at its previous settings. Figures, the wider-range collateral with sizes and the other candidates: `docs/hard/hard-m7-d1lane1.md`.

- *D1 amendment, 2026-10-28 (eighteenth): measured, not adopted.* The user approved "measure first" for a `-G0` cut of `func_8002D4B8` (`game_8002D004.c`, the 0x20-byte primitive), with the honest array extern only. With `Effect_sprite_queue_count` as the array (`extern s32 Effect_sprite_queue_count[];`, `[0]`) the function has 6 differing lines (score 230) at both `-G0` and `-G32`: the compiler keeps one `lui/addiu` base in `a2` for the load and the store, the target has a `lui/lw` and a second `lui at; sw`. Sized `[1]`, `*Effect_sprite_queue_count`, `[0]++`, `u32` count, mixed deref/index and a store after the table store (12 lines) all give the same 6 lines. Only the scalar extern for the array object gives 1 line (score 5) at `-G0` (5 lines, 76 B at `-G32`), and that is UB (refused). Neighbours at `-G0` and `-G32` are identical (`Effect_take_sprite_primitive` 6 and 6 lines, `Effect_draw_queued_sprites` 75 and 75, `Model_rows_copy_with_delta` 44 and 44, `Math_pack_divmod_scaled` MATCH at both), so a cut would change none of them. No cut, no config change; `func_8002D4B8` stays FUNCTIONAL.
- *D1 amendment, 2026-10-29 (nineteenth): measured, not adopted.* The user approved "measure first, keep only on a gain" for per-function settings on the three identical 248 B line-slot creators (st0e `func_8010E2D4`, st14 `func_80105D28`, st1a `func_801292AC`), whose target keeps `a0..a3` in their home slots (frame 0x20) where every C form spills them to `s` registers (264 B). Measured: `-O0`/`-O`/`-O1`/`-O2`/`-O3`, 17 single `-fno-*` flags, `-G0/8/32`, and cc1 2.6.3-psx, 2.7.2-cdk, 2.8.1-psx with `-O1`/`-O2`/`-fno-schedule-insns`: best 57 lines off (`-fno-schedule-insns`), never below 260 B against 248 B, the frame shape unchanged. No cut, no config change. Figures: `docs/hard/hard-m7-d1frame1.md`.
- *D1 amendment, 2026-11-02 (twentieth): `-O2 -fno-expensive-optimizations` for LOGO's `func_80011940` alone.* The user approved "measure the narrowest per-function setting, keep it only on an exact MATCH". The function (292 B, the CD read start of a logo strip) forms the address of `D_80059C40` again before each of its three `Logo_cd_control_b` calls; at `-O2` cse keeps it in a saved register (288 B, 25 differing lines, score 875). Measured as a whole-file `opt` on `main.c` (lines/score): `-fno-gcse`, `-fno-cse-follow-jumps`, `-fno-cse-skip-blocks`, `-fno-strength-reduce`, `-fno-thread-jumps`, `-fno-caller-saves`, `-fno-force-mem`, `-fno-function-cse`, `-fno-defer-pop`, `-fno-peephole` 25/875 each (no change); `-fno-rerun-cse-after-loop` 27/1475 (280 B); `-fno-schedule-insns` 49/2083; `-fno-schedule-insns2` 42/1531; `-fno-expensive-optimizations` 15/75 (13/65 with the strip stores written `[3]`..`[0]`, the remaining lines only relocation names and offsets of the neighbours that move). Cut into a file of its own (`src/logo/main_80011940.c`, 0x2140..0x2264 of the LOGO text; the rest of the program after it in `src/logo/main_80011A64.c`, at the unit's `-O2`) with only that flag, it MATCHES (`tools/diff.py`), and every other LOGO function keeps its result (`Logo_cd_ready_cb`, `Logo_cd_sync_cb`, `Logo_scene_run`, `Logo_scene_launch` MATCH as before); `make check` byte-identical. LOGO is not in the shift census (no change). `tests/test_expected.py` and `tests/test_compilers_config.py` follow.
  - Mechanism: `units.logo.files: {src/logo/main_80011940.c: {opt: "-O2 -fno-expensive-optimizations"}}`; the first file to use the per-file `opt` of 2026-09-30.
- *D1 amendment, 2026-11-04 (twenty-first): one extern addressed absolutely, `Boot_task_state` in `game.c`.* The user approved (2026-11-03) "a per-symbol absolute extern for `Boot_task_state`, measure first, keep only on a match" for `Boot_run_task` (112 B, the task thread's state loop). With the task record written as the two-byte struct it is (`{s8 state; s8 sub;}`) the loop shape is the original's, and the only difference is addressing: at `-G32` the sized extern (2 bytes) goes through `$gp` (8 lines, 104 B against 112 B, score 240, `docs/hard/hard-m7-retry12c.md`), while at `-G0` or with an unsized extern cc1 keeps the address in `s0` (23 lines, 120 B). The original treated the object as small (no CSE) but its assembler placed it absolute, as with `Frame_vsync_cb`. With cc1 still at `-G32` and only maspsx told that the symbol's size is unknown, it MATCHES (`tools/diff.py`), and `make check` is byte-identical; `Boot_task_state` has no other user in `game.c`, and no other symbol or function changes. The extern is declared as a one-element array (`extern TaskStateRec Boot_task_state[1];`, still sized, 2 bytes) because the loop passes its address (extentlint check 2); that form matches the same way.
  - Mechanism: `units.main.files: {src/main/game.c: {absolute_externs: [Boot_task_state]}}`. `configure.cc_stages` then runs maspsx through `tools/extern_absolute.py`, which rewrites `.extern Boot_task_state, N` in cc1's output to `.extern Boot_task_state, 0` (size 0 = unknown, absolute, under the maspsx extern patch, §4); cpp, cc1 and `as` are unchanged, and the rule is named after the list (`cc_main_abs_d_80098b1c`). The file keeps the unit's `-G`, so it is still provisional and the `-G` tripwire still probes it (its `-G64` twin goes through the same wrapper). `tests/test_extern_absolute.py`, `tests/test_compilers_config.py` and `tests/test_configure.py` follow.
- *D1 amendment, 2026-11-10 (twenty-second): one extern addressed absolutely, `D_80098844` in `game_80043F34.c`.* The user ruled (2026-11-10, question 29) that `D_80098844`, one word in main RAM holding the per-kind table's address, is a scalar `u32` in every unit, main measured first and kept only if no MATCHING function is lost. Measured (m7-rul29a r1): the scalar in `game_80064060.c` alone is byte-identical (its writer `func_8006471C` reaches it through `$gp` as the original does); in `game_80043F34.c` it costs `Stage_pickup_drop_first` (220 B against 224 B, 7 lines, score 135) and `func_80047228` (236 B against 240 B, 7 lines, score 135), which the original assembled as an absolute `lui`/`%lo` load but a sized scalar at `-G32` puts on `$gp`. The unsized `[]` had hidden the size. The user approved (2026-11-10, question 30) the twenty-first amendment's mechanism for this symbol; with it both functions MATCH and `make check` is byte-identical, with no other symbol or function changed.
  - Mechanism: `units.main.files: {src/main/game_80043F34.c: {absolute_externs: [D_80098844]}}` (rule `cc_main_abs_d_80098844`); the file keeps the unit's provisional `-G32` and is still probed. `tests/test_compilers_config.py` follows.
- *D1 amendment, 2026-11-11 (twenty-third): one extern addressed absolutely, `Effect_sprite_queue_count` in `game_8002D004.c`.* The user approved (2026-11-11, small Q2, under the 2026-11-10 Q35 measure-first rule) `Effect_sprite_queue_count`, the effect queue's count word, as `extern s32` (a scalar, `include/stgmodel.h`; it was `[]`) plus `src/main/game_8002D004.c: {absolute_externs: [Effect_sprite_queue_count]}`. The two appenders `Effect_take_sprite_primitive` (0x28-byte primitives) and `func_8002D4B8` (0x20-byte) load and store the count by `lui`/`%lo` with one `lui` each; with the `[]` extern the plain C kept one `lui` for both (5 differing lines, score 225). With the scalar and the entry both MATCH (`tools/diff.py`), and `make check` is byte-identical: every other function of `game_8002D004.c` (incl. `Effect_draw_queued_sprites`, `Effect_draw_queued_squares`) and of `game_8002C794.c` (`-G0`, `Stage_reset_low_work` clears the same word) is unchanged (m7-rul111b r1; the trial was m7-regperm3's).
- *D1 amendment, 2026-11-11 (twenty-fourth): a second symbol in `game.c`'s list, `Frame_vsync_count`.* The user approved (2026-11-11, small Q1) `Frame_vsync_count`, the vsync interrupt counter, as `extern volatile s32` (a scalar; `volatile` because the interrupt writes it, as `Logo_vsync_count` for the MATCHING `Logo_vsync_cb`) and `src/main/game.c: {absolute_externs: [Boot_task_state, Frame_vsync_count]}`. The VSync callback `Frame_vsync_cb` then adds 1 and reloads the word by `lui`/`%lo` as the original does and MATCHES (it was 7 differing lines, 36/40 B); `make check` is byte-identical, `Boot_run_task` still MATCHES, and the rule is `cc_main_abs_d_80098b1c_frame_vsync_count` (m7-rul111b r1).

- *D1 amendment, 2026-11-11 (twenty-fifth): a third symbol in `game.c`'s list, `D_80098934`.* The user approved (2026-11-11 11:25, Q-F1) the display-buffer address as scalar `extern u32 D_80098934` in `game.c` only; the other main units keep `[]` under the cross-declaration exception. The new list is `src/main/game.c: {absolute_externs: [Boot_task_state, Frame_vsync_count, D_80098934]}`. Measured (m7-rul1111c r1): `Game_run_frame_loop` improves from 45 to 15 differing lines (9 by name), but stays FUNCTIONAL because the final delay-slot form has no honest C (Q-F3). `Game_system_init`, `Debug_draw_crash_screen` and `Title_update_scene_frame` are byte-identical; `make check` is green.

- *D1 amendment, 2026-11-18 (twenty-sixth): one extern addressed absolutely, `Load_stream_cursor` in `game_8001DD88.c`.* User Q35 (2026-11-10) approved measuring `absolute_externs: [Load_stream_cursor]` at the unit's provisional `-G32`. The setting restores the stream pointer's `lui`/`%lo` load and store in `Load_read_stream_halfword`. The byte-pair read and the F1 boundary on the high-byte store complete the match at 56 bytes. The form was kept as FAKEMATCH (carry-temp, F1) under ruling (a) on 2026-11-18. The other function in the file, `Load_copy_halfword`, remains byte-identical.
- *D1 amendment, 2026-11-19 (twenty-seventh): one extern addressed absolutely, `D_800987B0` in `game_80063BA8.c`.* The user approved (user 2026-11-19, m7-ubfree1 question 1) `D_800987B0`, the 12-byte request record, as a sized one-record array `extern ReqRec D_800987B0[1]` (the `TaskStateRec Boot_task_state[1]` form; `include/reqrec.h`: `u8 active` at +0, `u8 flags` +1, `u8 phase` +2, `u8 f03` +3, `u8 arg_a`/`arg_b` +4/+5, `s16 f06` +6, `s32 value` +8; it was `s32 []` with the separate externs `D_800987B1`/`B2`/`B4`/`B8`) plus `src/main/game_80063BA8.c: {absolute_externs: [D_800987B0]}` (rule `cc_main_abs_d_800987b0`). The request post `Player_post_request` stores the active, flags and phase fields by their own `lui`/`%lo` each and the rest through the record's address held in `$t0`; with the `[]` extern the active-byte store went through that register (5 differing lines, score 125, 100 vs 104 B) and only an undefined `D_800987B1[-1]` matched. With the sized record and the amendment `Player_post_request` MATCHES (`tools/diff.py`) and `make check` is byte-identical: `Player_clear_request` (the three word clears, now `PS1_SET_BYTE_QUAD`, `PS1_SET_BYTE_BYTE_HALF` and `value`) still MATCHES; the phase halfword store of the post is `PS1_SET_BYTE_PAIR(phase, f03, ...)` (+3 is written only with +2, the 2026-11-10 Q26 named-byte ruling) and `Player_step_request` (704 B) is FUNCTIONAL: with the amendment its `#ifdef NON_MATCHING` body builds byte-identical (`tools/diff.py --nonmatching` MATCH; without it, 31 lines, score 823: its own `lui`+`lb` of the active byte needs the absolute `D_800987B0`), but it stays behind the guard because it indexes the 16-byte `Player_request_hold_bits` with an unchecked u8 (m7-ubfree2 r1 promoted it; m7-ubfree2fix r1 restored the guard, `docs/hard/hard-m7-ubfree2.md`). Its promotion depends on this amendment and on a proof of the index range.

- *D1 amendment, 2026-11-20, Q35 (debug text): two externs addressed absolutely in `game_800203A8.c`.* The debug-text drawer accesses the cursor `Debug_text_page_shown` and the queue end `Debug_text_queue_end` by `lui` and `%lo`. Under the user's 2026-11-10 Q35 ruling, the file keeps its provisional `-G32` and sets `absolute_externs: [Debug_text_page_shown, Debug_text_queue_end]`. It matches at 1,104 bytes with the repeat-threshold branches and glyph setup written in plain C. The full disc comparison verifies unchanged neighbours.
- *D1 amendment, 2026-11-27 (twenty-eighth, user 2026-11-27 mainq1 Q1): one extern addressed absolutely, `D_80098934` in `game_800485E4.c`.* The user ruled (2026-11-27 ~09:15, "Go with your recommendations", the m7-mainpromo6 Q3 recommendation: one bounded try under the per-file route, kept only if every other function of the file stays byte-identical, `make check` is green and the ordering-table code keeps the libgpu macros); m7-mainq1 measured it, and the user accepted it on 2026-11-27 (mainq1 Q1, option (a), "per case") with the spelling change it needs in four FAKEMATCH bodies. `game_800485E4.c` now declares the display-buffer address as scalar `extern u32 D_80098934` (as `game.c` does since the twenty-fifth); `include/startscr.h` no longer declares it, and `game_8005ECE0.c` and `game_8006259C.c` keep their own `[]` declaration. List: `src/main/game_800485E4.c: {absolute_externs: [D_80098934]}`. `Moji_sub_0A_frame_flash` (644 B) links its second DR_MODE with `addPrim`, whose two table reads the original serves from one load of `D_80098934` while it reloads the layer byte after the tag store: cc1 keeps a fixed-address scalar across a store into a structure through a pointer, so only the scalar gives one load (the `[]` form reloads it, 7 differing lines, score 325; a `db` local held `&D_80098934` in a saved register, 17 to 21 lines, m7-mainpromo6). With the amendment the in-place body with the plain macro MATCHES (`tools/diff.py`) and leaves its guard (MATCHING, its functest kept); `make check` is byte-identical, so every other function of the file (its other `D_80098934` readers `MOJI_LINK_OWN`, `Hud_draw_sprite`, `Hud_draw_sprite_coloured` and the rest) is unchanged (m7-mainq1 r1, m7-mainq2 r1). The scalar changes how the file's other readers spell it: `D_80098934[0]` becomes `D_80098934`, and the `disp` locals that held its address (`Hud_draw_sprite`, `Hud_draw_sprite_coloured`, `Map_view_draw_cells`, `Map_draw_marker_frame`) are gone: each reads the scalar directly and still MATCHES (`tools/diff.py`). Four of those bodies are FAKEMATCH (`Hud_draw_sprite`, `Hud_draw_sprite_coloured`, `Map_backdrop_draw`, `Map_view_draw_cells`); their spelling change is accepted per case, one exact `config/lint_accepted.yaml` entry each (user 2026-11-27 mainq1 Q1 (a); no general rule). Precedent: `game.c`'s scalar `D_80098934` with `absolute_externs` (Q-F1 2026-11-11, the twenty-fifth).
- *D1 amendment, 2026-12-02 (twenty-ninth, user 2026-12-02 FP8-Q2 (b)): one more extern addressed absolutely in `game_800203A8.c`, `Map_tile_queue_count`.* The tile queue's count (0x8009886C) is a scalar that the original reaches by its own `lui` and `%lo` at every access: `Tile_draw_by_depth` loads it and stores it back, each with its own address, and `Map_draw_tiles`, `Map_window_draw` and `Map_draw_queued_tiles` store or load it once. A scalar extern goes through `$gp` at the file's `-G32`, so the unit declared it `extern u32 Map_tile_queue_count[]` and wrote `[0]`; in `Tile_draw_by_depth` that form keeps the address in one register for the load and the store. The user approved (2026-12-02, FP8-Q2 (b), on the measurement in `docs/hard/hard-m7-fablepass8.md`) the scalar `extern u32 Map_tile_queue_count` with the symbol added to the file's list: `src/main/game_800203A8.c: {absolute_externs: [Debug_text_page_shown, Debug_text_queue_end, Map_tile_queue_count]}`. Measured in MJS (m7-fp8form1): every other function of the file and every other file stays byte-identical (`make check`, all 251 files), so the three neighbours that use the count compile as before. `Tile_draw_by_depth`, FUNCTIONAL, goes from 14 differing lines (score 525) to 16 (score 180, 428 against 424 B: what is left is the pad store that item (a) of the same ruling removes), and with item (a) to 2 lines (score 15). It is not an exact MATCH (the last lines are in `docs/hard/hard-m7-fp8form1.md`): the entry is kept on the user's ruling, which names the symbol, not on the exact-MATCH condition of the per-symbol settings rule. `tests/test_compilers_config.py` pins the list.

- *D1 amendment, 2026-12-03 (thirtieth, user 2026-12-03 TG1-Q1 (b)): `src/main/model_jointed_unflagged.c` is assembled as aspsx 2.34.* It holds `Model_draw_jointed_pools_unflagged` (0x8002DE5C, 144 B) and `Model_draw_jointed_unflagged` (0x8002DEEC, 1,252 B); -G stays main's 32.
  - Why: the two functions load small constants by `ori r, $zero, n` and one byte table by `lui $at; ori $at; addu`, which aspsx 2.56 does not do; no other cc1 output in the game has either (`docs/hard/hard-m7-lane6.md`, m7-lane6big13). For the whole of the old file 2.34 would change 13 of 62 functions (`docs/hard/hard-m7-toolgap1.md`), so the two have their own file.
  - Measured: both link as MATCH (`tools/diff.py`) at 2.34. At 2.56 `Model_draw_jointed_pools_unflagged` is 2 words off.
  - The cut is three files: `game_8002D004.c` (up to 0x8002DE5C), `model_jointed_unflagged.c` and `game_8002E3D0.c` (up to 0x80031418).
  - Mechanism: `units.main.files: {src/main/model_jointed_unflagged.c: {aspsx: "2.34"}}`, passed to maspsx by `configure.cc_stages`, plus maspsx patch 0002 (section 4). The `-G` tripwire still probes the file, at 2.34.
- *D1 amendment, 2026-12-04 (thirty-first, user 2026-12-04 OF6-Q1): one extern addressed absolutely, `Pool_player_in_use` in `game_8002E3D0.c`.* The file declares the player membership word as scalar `extern u32 Pool_player_in_use` (it was `[]`) and keeps its provisional `-G32`. `Stage_spawn_entry_list` (the spawn list, 1,088 B) and `Pool_apply_flags` (the hold flags, 1,304 B) load and store the word by `lui`/`%lo` each; with the `[]` extern cc1 shares one address register between the load and the store. Both leave their guard and MATCH as plain C (MATCHING, functests kept), and `make check` is byte-identical, so the file's other functions are unchanged (m7-opusform6 r1, m7-of6apply1 r1; `docs/hard/hard-m7-opusform6.md`).
- *D1 amendment, 2026-12-15 (BOOTG-Q1 (a)).* For `Boot_start_title_task` in `game.c` alone, this reverses F-Q1 for the form using `PS1_SET_BYTE_QUAD` and two `TaskRec` field stores at +4 and +8. Adding `Title_task_rec` gives `absolute_externs: [D_80098934, Title_task_rec, Boot_task_state, Frame_vsync_count]`. The third symbol was named `D_80098B1C` at the time of the ruling.

### -fno-expensive-optimizations, observed and not adopted

Observation for `src/main/game_80017618.c` (2026-09-30). **Not adopted**: the user decided (2026-09-30) to keep the
mechanism (below) and to enable the flag on no file; the loader file stays at the unit's `-O2`.

- *Observed.* At the unit's `-O2` cc1 keeps the address of a global that a function uses several times in a saved
  register across calls. The original rebuilds the address before each use (the loader's `func_8001C95C`,
  `Cd_read_buffer_start`, `Cd_ring_read_start`, `Cd_state_read_range`). Compiling the whole file in a scratch object at `-O2
  -fno-expensive-optimizations` (the rest of the pipeline unchanged, `-G0`):
  - `func_8001C95C`: exact match (83 differing words and 8 bytes too large at `-O2`). The two variables it compares must be
    `u32`: a signed type gives a signed comparison. The C is in `docs/hard.md`.
  - `Cd_read_buffer_start`, `Cd_ring_read_start`, `Cd_state_read_range`: nearer but not matching (7, 16 and 8 differing lines, against
    56, 53 and 57 words at `-O2`).
  - `func_8001CD60` (now `Cd_ready_cb_buffer`; MATCHING at `-O2`): 64 differing words and 8 bytes too large. The original keeps the ring-buffer
    address in a saved register, the opposite of the four above.
  - `func_8001D494` (now `Cd_enqueue_2`; MATCHING at `-O2`): 2 words, one branch delay slot filled with the other of two moves.
  - `Cd_enqueue_7_id`: 34 words at `-O2`, 35 with the flag (its index folding is not a flag matter).
  - Every other MATCHING C function of the file (34 more, `Memory_copy_words` included) keeps its bytes.
- *Other settings tried,* on those functions, through the same kind of scratch compile: `-O1`, `-fno-rerun-cse-after-loop`,
  `-fno-cse-follow-jumps`, `-fno-cse-skip-blocks`, `-fno-strength-reduce`, `-fno-thread-jumps`, `-fno-caller-saves`,
  `-fno-force-mem`, `-fno-gcse`, `-fno-defer-pop`, `-fno-schedule-insns`, `-fno-schedule-insns2`, `-fno-delayed-branch`
  (and `-fno-regmove`, `-fno-peephole2`, `-fno-rerun-loop-opt`, which this cc1 does not know). None of them brought the four
  functions closer; `-O1`, the two scheduling flags and the delayed-branch one each change the code of many matching
  functions. Only `-fno-expensive-optimizations` moved them.
- *Why no split.* `CD60` sits between `CC7C` and `CF98`, the two halves of one reader pair that want the flag, and it
  matches only at plain `-O2` in its natural form, so there is no contiguous range of the file to give the flag to. The
  file's original translation units are not visible in the code bytes (no padding between functions, the four jump
  tables are contiguous, the small-data globals of the loader and of the file's other code overlap in address).
- *Whole-file variant.* Enabling the flag for the whole file did make every MATCHING function match again, but only after
  `CD60` and `D494` were rewritten into forms the permuter found (`CD60`: the ring address assigned to a local inside
  the first call's argument and reused by the second `CdGetSector`; `D494`: the inner copy loop wrapped in `do { } while
  (0)`). Those forms are permuter-shaped, not natural C, which is why the variant was not kept. With it `C95C` matched
  and `CC7C`, `CF98`, `B89C` stayed at 7, 16 and 8 lines.
- *Decision.* 2026-09-30, user: tooling only. The per-file `opt` mechanism and its tests stay; no file uses it; `CD60`
  and `D494` keep their natural C; `C95C` stays `INCLUDE_ASM` (its C is kept in `docs/hard.md`). Revisit if a later
  function of this file, or a new file split from it, matches only with the flag.
  Confirmed 2026-09-30, user, when closing M4: the four functions stay `INCLUDE_ASM` as documented hard
  (`docs/hard.md`) and M4 closes without them (`docs/PLAN.md`, Part 3). Also revisit if functions in other files match
  only with the flag.
  Revisited 2026-10-28 (seventeenth amendment, above): `C95C` alone in a file of its own matched only with a scalar extern for an array object (UB, refused); measured, not adopted. All five stay as documented.
  Revisited 2026-11-02 (twentieth amendment, above): adopted for LOGO's `func_80011940` alone in a file of its own, the first file to use `opt`.

### -G for overlays

- *Measured.* No gp-relative data access in any overlay: over the 7,916 function bodies delimited in
  all 44 payloads (prologue and call-target starts, each ending at a return), none loads or stores
  through the global pointer. Eleven words in six payloads look like such accesses in a linear
  disassembly but are data decoded as instructions. By contrast 1,484 absolute address-build-plus-access
  sequences in 32 payloads target the main EXE's small-data window.
- *Interpretation.* That is what `-G0` looks like. It is an absence of evidence over the functions the
  scanner delimits, not a proof over every byte.

### -G for LOGO

- *Measured.* Five batch 4 entries touch small global scalars, each defined as a separate object in
  the entry's own file. The three with byte-sized globals (`func_800118cc`, `func_80012094`,
  `func_80011004`) match only at `-G0`; at any higher value the compiler places those globals in small
  data and the code is a different size. The two with 4-byte scalars (`func_80010c18`,
  `func_80011680`) match at `-G` 0, 1 and 2 and fail from 4 up. LOGO's crt0 sets the global pointer, but game code (0x80010000–0x8001262c) has no gp-relative
  access at all; the single provisional hit in the library range is counted separately in
  `docs/exe-layout.md`.
- *Interpretation.* `-G0` is right if those globals are separate objects (the byte-sized ones rule out
  anything above 0). An aggregate model (the
  counters as members of a larger object) is not refuted: absolute access then holds at any `-G`
  smaller than the aggregate. `-G0` is the value shared by every in-file definition model and the
  smallest the target allows. Before the maspsx extern patch (§4), a plain `extern` declaration matched at every `-G`, the
  pipeline limit and not evidence; after it, a small `extern int` behaves like the definitions
  (checked on `func_80010c18`).

## 3. Scoring rules

- **Linkage relaxation.** The binary usually cannot say whether a global was a common symbol, a
  file-local common symbol, an initialized definition, or an `extern` defined elsewhere. An entry
  counts on an axis only if every linkage model the binary allows gives the same answer on that axis.
  Where the models disagree, the entry is scored on the axes where they agree and is neutral on the
  rest. Example: `Actor_test_pool_room` is scored as `static`, which matches at aspsx 2.56/2.67/2.77 ×
  `-G` 16–64 (24 of 224 configurations); as an external common symbol it matches only under aspsx 2.77
  (8 of 224), because maspsx allows a nonzero-offset global-pointer access into a common symbol only
  from aspsx 2.70. Both models agree that `-G` >= 16 and cc1 is 2.7.2-psx, so those are what it
  scores; the aspsx difference is an unscored note and is not evidence either way.
- **Relocation masking.** The compiled object's relocation table decides which words are masked
  (jump/call targets, high/low address halves, global-pointer offsets), and the identical mask is
  applied to the target bytes at the same offsets. The mask location comes from the compiled side, never
  from inspecting the target. Sizes are compared before masking; a size difference is a mismatch.
- **Corpus construction.** Object sizes in the source are the minimum the target evidences; no padding
  was added to force a split (a member of a known aggregate has padding up to it, and an object of
  unknown extent is an incomplete type), and dropped candidates (those that never reached an exact match) are
  not scored.

## 4. Pipeline limit and the maspsx extern patch

Upstream maspsx (pinned at 7686f84) does not use the compiler's size information for `extern` objects
when choosing gp-relative addressing. The compiler does emit that size metadata (`.extern name, size`),
and maspsx preserves it in its output but skips it when classifying accesses; the final assembler is
fixed at `-G0`, so the access stays absolute. Unpatched, a small global defined in another file never
becomes gp-relative in this pipeline, at any `-G`. The batch 4 review of the corpus confirmed the effect
by feeding the same maspsx output to the assembler at `-G4`, where an external 4-byte counter became
gp-relative and the function shrank from 40 to 28 bytes. The M2 corpus's LOGO entries work around it by
defining each small global in the same file as the function that uses it.

### maspsx extern patch

Decided as Option B (2026-09-28): fix maspsx's classification. Raising the final assembler's `-G`
(Option A) was rejected: it overrides maspsx's per-version behaviour rather than fixing the classification.
The fix is `tools/maspsx-patches/0001-extern-small-data.patch`, a plain diff against the pinned
submodule (no fork, no pin bump), applied by `tools/maspsx-patch.sh` from `make setup` (or alone with
`make maspsx-patch`; `tools/maspsx-patch.sh status|revert`). Application is idempotent, and a patch that
no longer applies fails loudly. The submodule's working tree stays modified, so `.gitmodules` sets
`ignore = dirty` for it: the superproject's `git status` stays clean, while a moved pin still shows.
`tests/test_maspsx_extern.py` fails fast on an unpatched checkout. Because `ignore = dirty` also hides
any other edit inside the submodule, `tools/maspsx-patch.sh status` (and so that test) additionally fails
if `tools/maspsx` differs from the pin plus the patches in any way (edited file, a change staged in the
submodule's real index, untracked file). The real index is only read, never written.

Rules the patch implements (`.extern` symbols get their own table; they are never emitted, since the
definition lives in another unit, and a symbol this unit defines, in any section (`.data`, `.rdata`,
`.sdata`, `.bss`, `.comm`, an explicit `.section`; a label counts alone on its line or followed by a
directive or comment) and whichever comes first, the `.extern` or the definition, is dropped from it):

| Case | Behaviour | Based on |
|---|---|---|
| 0 < size <= `-G` | small data: load/store go `%gp_rel(sym)($gp)` | GNU as `.extern` (measured with the installed binutils at `-G8`: sizes 1, 4, 8 gp-relative; 9, 64 absolute); the batch 4 review |
| size > `-G` | absolute | same |
| size 0 or missing | absolute (unknown size) | GNU as (size 0 stays absolute); cc1 emits no `.extern` for incomplete types anyway |
| `-G0` | no-op (byte-identical to unpatched) | no size is <= 0 |
| `sym+offset` | gp-relative only from aspsx 2.70 (`gp_allow_offset`), treated like `.comm` | **assumption**: no ASPSX fixture covers `.extern`; `.comm`, which is also declared-not-defined, is the closest modelled case |
| `la sym` | gp-relative only from aspsx 2.80 (`gp_allow_la`) | maspsx's existing rule for sdata/sbss/comm |

The two assumptions (ASPSX follows GNU as on size 0, and treats `sym+offset` like `.comm`) need a real
ASPSX to settle; `aspsx/ASM/GP_OFFST.S` covers only `.comm` and `.lcomm`.

### maspsx old-aspsx patch

`tools/maspsx-patches/0002-old-aspsx-negative-offset.patch` (2026-12-03, the thirtieth D1 amendment) is applied like 0001. A load or store with a
numeric offset below -32768 becomes `lui $at; ori $at; addu $at, $at, base; op 0($at)`, for an aspsx below 2.50 only (maspsx's `expand_li`). From
2.50 on nothing changes: main `func_800221E0` and `func_8002196C` have such offsets at 2.56. Test: `tests/test_maspsx_old_aspsx.py`.

### maspsx hi/lo load patch

`tools/maspsx-patches/0003-hilo-load-nop.patch` (2026-12-08, m7-maspsxnop1; F246 of `docs/hard/hard-m7-toolgap1.md`) is applied like 0001
and 0002. ASPSX puts a `mult`/`div` at least two instructions after `mflo`/`mfhi`. With one instruction between, maspsx already adds a `nop`
after a store, `li` or other one-op instruction, but gave up on every load and left it to the load-delay rule, which adds a `nop` only when the
`mult` reads the loaded register. The patch adds the `nop` after a **one-instruction** load (`l{b,bu,h,hu,w,wl,wr} $r,N($base)`,
-32768 <= N <= 32767, not a macro), after any label that stands between the load and the `mult`. Unchanged: symbol and `%lo` loads (they
expand or go through `$gp`), out-of-range offsets, `.set noreorder`, the expanded-div case whose load reads the quotient's register, and
aspsx below 2.30 (no hi/lo rule). Where the `mult` reads the load the bytes are the same as before (one `nop`). Evidence: in the split asm the
pattern `mflo/mfhi; load; nop; mult/div` occurs 48 times and without the `nop` never. Whole-tree proof and results:
`docs/hard/hard-m7-maspsxnop1.md`. Test: `tests/test_maspsx_hilo_load.py`.

### Extern redeclaration

With the patch, five main-EXE entries stopped matching at `-G` 8 and up (24/24 fell to 19/24 at the
leading configurations), because each declared a small scalar `extern` for data the target reaches by
absolute address. The declarations were wrong, not the tool: a real object reached absolutely at
`-G` 32 is larger than 32 bytes, has an extent this unit does not know, or lives in a `-G0` unit. The
sources were redeclared in this order of evidence: a member of a known aggregate when the address lies
inside one and its size is known (a struct with padding up to the member and out to the known size),
else an incomplete array type, which cc1 emits without a size, so it stays absolute at any `-G` and
its extent is recorded as unknown. A base without a known size, or bytes with no evidenced base, gets
the incomplete type, not an invented extent.

| Entry | Declaration now |
|---|---|
| `func_8001fde4` | status byte as a member of `Game_work` (0x800c1b10, 0x210) at +0x52 |
| `func_8005d528` | three bytes as one anonymous object `D_800BBD81` (lowest address), incomplete array type, extent unknown; membership in `Moji_work` not established |
| `Actor_test_pool_room` | three globals as members of `Player_work` (0x800b51b0, 0x5f4) at +0x170, +0x4f7, +0x528 |
| `func_8005ece0`, `func_8001dee4` | one 32-bit and one 16-bit global, in no known aggregate: incomplete array types, extent unknown |

All five match again at every `-G` they matched at before, at the leading cc1/aspsx/char. The 19 other
entries have no small scalar externs except `func_801d8e84`'s four (support overlay, `-G0`, where the
patch cannot change anything); the LOGO entries keep their in-file definitions and their recorded
`g: 0`, and `func_80010c18` still matches at it.

The full matrix rerun (`--char both`, 224 configs, 2,688 cells) is identical to the pre-patch run in
every count, tie and ranking except the two weakest compilers: 2.7.2-cdk falls from 9/24 to 7/24 and
2.8.1-psx from 6/24 to 5/24. Each drop is real evidence, not a scoring artefact; the models compared
were run through the real pipeline (patched maspsx, the actual cc1 and `-G`), not on the old sources at
a nonzero `-G` through the unpatched maspsx, which is not a `-G0` build:

- `func_8001fde4`: as a `Game_work` member and as an incomplete-type extern the result is identical
  (72 of 224 configs). The old scalar matches nowhere: it is gp-relative at every `-G` above 0, and
  compiled as a genuine `-G0` build (cc1 and maspsx both at `-G0`) it is 96 bytes against the target's
  84 under all four cc1s. No viable model passes under 2.7.2-cdk, so the entry counts against it.
- `func_8005d528`: the old scalars match only at `-G0`, and only under 2.7.2-psx and 2.6.3-psx (6 of 224),
  never under 2.7.2-cdk or 2.8.1-psx. One object, whatever its declaration form or extent, matches under
  the same two compilers only. So the entry counts against 2.7.2-cdk and 2.8.1-psx. Three separate
  incomplete-type externs match nowhere, which is evidence that the three bytes are one object: the
  target's code shape (one address build, then indexing) does not fit three separate ones.
- Membership. The three bytes are 0x6c9, 0x6cd and 0x6cf past `Moji_work`'s base (0x800bb6b8), but
  nothing found ties them to it: the one bounded whole-object operation on `Moji_work` (a loop over five
  0xc4-byte entries) ends at +0x3d4, and accesses through its exact address reach only +0xc2. So the
  object is named for its lowest address and its extent is a hypothesis. Tested extents: unknown or 0x6d0
  bytes, all `-G`; 7 bytes, `-G0` and 4 only; 16 bytes, `-G` 0 to 8; 0x40 bytes, `-G` 0 to 32. Whatever
  the extent, the bytes are reached absolutely at `-G` 32, so it is above 32 bytes or unknown.
- `func_8005ece0` and `func_8001dee4`: the old scalar, compiled as a genuine `-G0` build, matches the same
  cc1, aspsx and char sets as the incomplete-type extern, but only at `-G0`; the extern matches at every
  `-G`. The models agree on everything but `-G`, so these two entries separate no `-G` value. The `-G0`
  exclusion (§2) comes from other entries.

`Actor_test_pool_room` gives identical results under every model tried, except the old three scalars, which
now match nowhere. None of this touches the `-G` result: the leading configurations still tie at 24/24 (cc1 2.7.2-psx, unsigned char, aspsx
2.56/2.67/2.77, `-G` 16/24/32/64), `-G0` is still three entries short, `Actor_test_pool_room` still needs
`-G` >= 16, and D1's `-G` >= 32 bound comes from the initialized `.sdata` definitions, not from these
declarations.

## 5. Corpus

`tools/compiler_corpus/corpus.yaml` holds every entry's address, size, tag, source path and notes on
how its function boundary was confirmed. Sources are our own C under `tools/compiler_corpus/src/`.

| Unit | Entries (address, size in bytes; tag) |
|---|---|
| main (10) | `Title_reset_task_state` 12, `func_80050b68` 12 (leaf-arithmetic); `func_8005ece0` 188 (jump-table-switch); `func_800310cc` 204 (signed-division); `func_8001ddc0` 36, `func_8001fde4` 84 (gp-relative); `func_80030cf0` 64 (many-args); `func_8001dee4` 44 (loop); `func_8005d528` 76 (uchar-compare); `Actor_test_pool_room` 244 (g-threshold) |
| overlays (6) | st00 `func_80106218` 212 (signed-division, struct-field); support `func_801d8e84` 228 and st17 `func_80100778` 176 (jump-table-switch); shl_0d `func_800d91fc` 92 (loop); st03 `func_8010a49c` 80 (uchar-compare); st1a `func_8012b440` 188 (many-args, struct-field) |
| logo (8) | `func_80010c18` 40 (small-global); `func_800109f8` 204 (many-args); `func_80010ac4` 80 (struct-field); `func_80011680` 176 (loop); `func_800118cc` 116, `func_80012094` 324 (uchar-compare, small-global); `func_80010b14` 204 (struct-field, uchar-compare); `func_80011004` 224 (loop, small-global) |

Coverage gaps: LOGO has no signed division and no matched switch (its one jump-table function did not
converge); the corpus has no high-register-pressure function (the candidates
tried never matched exactly, and each was dropped without a score) and no GTE function (the GTE
path, from source through the toolchain, was not established or tested to completion within the time
box, so no GTE candidate was compiled and failed); gp-relative and `-G` evidence for
main comes from a handful of entries. `docs/PLAN.md` §1.5 originally planned 12 main and 6 LOGO
functions; the corpus that was completed has 10 and 8.

## 6. Reproducing

Needs `make tools` (compilers) and `make extract` (the target bytes are read live from the gitignored
extract; nothing is stored in the repo).

```
nice -n 10 .venv/bin/python tools/compiler_matrix.py -j4 --csv build/compiler_matrix/results.csv
```

That compiles all 2,688 cells and prints the ranked configurations. Restrict with `--unit`,
`--function`, `--cc1`, `--aspsx`, `--g` and `--char`. `tools/compiler_matrix.py --diff <function>`
prints a side-by-side comparison for one function. `tools/gpscan.py` produced the small-data window
scan behind §2.

## 7. Matching-form rulings

Which C forms count as MATCHING (plain C) and which keep a function FUNCTIONAL. Briefs and reviews cite this list; a new case is ruled by the
user and added here. `tools/devicelint.py` reads the device rulings below off the text (`--rules` lists each rule with its ruling and allowed reason); a new ruling gets a rule or an allowed
reason there.

- **Scheduling devices are not MATCHING** (2026-10-23): operations that cancel (`x++; x--;`), an empty `do {} while (0)`, unused pad locals, a
  constant parked in a local, statement orders that nothing in the logic explains, `volatile` added only to steer the scheduler, a condition
  that is always true because it tests an array object (an array member, local or extern used as a value) or an address `&x` / `&p->f`
  (devicelint D11, no allowed reason: the asm cannot hold the test), and an `if (...) A else B` whose two arms are the same statements once
  whitespace and comments are normalised (D12; allowed only when the condition has a side effect: a call, `++`/`--` or an assignment), and
  a pointer taken early to a global table's entry and dereferenced once after unrelated stores (D13, the F354 early pointer, 2026-11-03),
  and a cast word store or read at record offset 0x15C over the `u16` pair f15C/f15E (`*(u32 *)((u8 *)X + 0x15C)`, `*(u32 *)&X->f15C`;
  D14, refused 2026-11-04 in retry10d and retry13c, also as a union; no allowed reason). A
  function whose only matching form needs one stays FUNCTIONAL (or `INCLUDE_ASM`).
- **A read of a never-assigned local is undefined behaviour** (2026-10-23): FUNCTIONAL, since the PC build compiles the same C (st13
  `func_80107D40`).
- **A defined but unused memory read is MATCHING** when its comment gives the reason (2026-10-23, `func_8002D22C`).
- **Unsized `[]` externs reached by absolute address are MATCHING** (2026-10-23; section 4 prescribes them), and so is an extern given its real
  type, e.g. a record declared as the array it is (`D_800987B0`, m7-dwaudit2).
- **A dead variable reused as a loop counter is MATCHING** (user, 2026-10-24): e.g. `for (hdr = 0; hdr < 2; hdr++)` after `hdr`'s last read
  (`Actor_texture_apply_uv_offset`), with a comment that the reuse is NEEDED, when the variable is really dead there and the function uses no other device.
- **A narrow counter is MATCHING when the asm shows the original width** (user, 2026-10-24): e.g. `s16 slot` over four slots in st09
  `func_80107334`, where the asm sign-extends the counter with a shift pair after each step (only a halfword variable produces them) and no
  `s32` form matches; the comment cites that evidence, not the size difference.
- **An unused frame slot the siblings share is MATCHING** (user, 2026-10-25): e.g. `s32 tv[6]` where three are used in main `Model_draw_jointed`,
  when the same empty slot is in the frames of sibling functions (`Model_draw_jointed_st17`, `Model_draw_jointed_unflagged`), so it is most likely a dead local in the
  original source; the comment names the siblings and the slot. A pad local only one function has stays FUNCTIONAL.
- **One older-aspsx file** (user, 2026-12-03, TG1-Q1 (b); replaces "No older-aspsx setting" of 2026-10-25 and mainq1 Q2 of 2026-11-27 for two functions):
  main `Model_draw_jointed_pools_unflagged` and `Model_draw_jointed_unflagged` are in `src/main/model_jointed_unflagged.c`, at aspsx 2.34 (the
  thirtieth D1 amendment). No other file gets an older aspsx without a ruling.
- **A rename resolves the formlint findings it exposes in its callers** (2026-10-23); when that reaches another lane's files, the name stays a
  proposal in `docs/naming.md`.

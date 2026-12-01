# hard.md continued: m7-families5

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families5 (lane 3): the sweep stops FUNCTIONAL, then the families not tried yet

Base `38f6f0ec` (lane3 `90eb8cd4` with master `717f92b1` merged: master did not yet have lane 3's tip when the task started, and the sweep74/75 docs and the shared functests live on master).

### 1. The 700 B spawn-row walker (the stage 14 stop): FUNCTIONAL

`st0e:Stg_row_spawn_walk` = `st13:Stg_row_spawn_walk` = `st14:Stg_row_spawn_walk` (the normalised splits are identical, 175 lines each). One C body, `Stg_row_spawn_walk` in `include/ovl/stgrowspawn.h`
(a `static inline` under `NON_MATCHING`), called by one FUNCTIONAL wrapper per copy; the PS1 side stays `INCLUDE_ASM`. The honest form is the families4 form (708 vs 700 B, `docs/hard/hard-m7-families4.md`):
the target keeps `skip` in `s2` and the row pointer in `s1`, and the 0xE0 arm sits after the 0x60 arm's tail. What the asm does that the first reading missed: `skip` (`s2`) is cleared by **every row of
another kind than 0x20** and is *not* cleared by a 0x20 row, so a 0x20 row after a skipped row (of either kind) is skipped too; the functest has that as a literal row pair and a model-only control.

Functest `src/pc/functest/st13_Stg_row_spawn_walk.c` (one test for the three units): an asm model run over the same 2 MiB image (the real pool allocators and `func_8001DCD0`, the flag query `Sce_flag_test` a recording double
that answers from the image's flag table), 400 seeded scenes per unit (flag table, the three pools' in-use words, 1 to 7 rows), a literal scene of nine rows (the expected fields as numbers, the flag queries in order, no stray store
outside the used slots), 14 model-only controls (each differs on at least 18 cases) and 26 hand mutants of the C, **all caught**: the 0x35 sub-kind, `skip` cleared at every row, the 0x20 flag read from `f30`, the two selectors
swapped, the 0x60C clear left out or asked as 0x60D, the word +0x1C from the wrong halfword, the byte 7 shifted by 3, the end test `f00 > 0`, the 0xE0 halfwords swapped, the 0x20 object from the 0x60 pool, the word +0x18 from the
wrong halfword, a negated query, the selector 3 for 2, the other kinds keeping `skip`, the 0x60 arm setting `skip`, a wrong byte in each object, the 0xE0 record without its first byte, the 0x35 test without its sub-kind.
(An equivalent mutant exists and is not counted: sign-extending or zero-extending the halfword before `<< 16` gives the same word.)

### 2. The stage spawn pass copies (the stops the sweeps reached after 1): FUNCTIONAL

The re-run of the two stages (forged card, 60,000 frames, `ssweep.sh N 60000 600`, on the tree with only the walker converted) stopped where the brief's list did not point:
stage 14 at `st0e:func_8010D448` (932 B, ASM) and stage 26 at `st1a:func_80125E80` (932 B, ASM). Both have the asm of `st13:func_80108B70` under masking (`diff` of the normalised splits is empty), so they take the
same readable body as `st13`, `st14` and `st09:func_8011A09C` with their own tables (st0e `D_801109D4` / `D_80110B14`, st1a `D_80133458` / `D_80133598`, class 0x2F), and `stg_spawn_pass` runs them as its sixth and seventh units
(400 seeded scenes and the literal scene each; 1,705 checks in all). Hand mutants caught (st0e): the class byte 0x2F -> 0x2E (the run aborts in the entry lookup, which the fixture leaves without an entry for the wrong class),
the nibbles of the kind byte swapped, the z position from the tile's y; (st1a): the offset table's z entry one halfword off, the counter `D_800C1B8E` not bumped, the x bound inclusive, one object instead of two.
`st1a:func_80125840` (the 756 B GTE step the brief names for stage 26) is not the stop any more: it is MATCHING on this tree since m7-families1 (`docs/hard/hard-m7-families3.md`); the sweep logs of 74/75 were taken before that merge.

Stages 14 and 26 after the two commits (same command): stage 14 stops at `st0e:Stg_watch_init` (248 B, ASM, in no family: `tools/families.py` lists no copy), stage 26 at `st1a:MainGate_spawn_companion_kind_36` (144 B, ASM, in no family).

### 3. The 1,216 B stage-record watch (the 7-member family): the three ASM copies FUNCTIONAL

`st0e:func_8010918C`, `st14:func_801012CC` and `st1a:func_80124158` had the asm of `st00:func_80111810` (verbatim symbol shape: the data symbols differ only by one shift per unit). They take the FUNCTIONAL body of `st09:func_801179AC`
with their own six data symbols (the pad copies and the pair array), and `st00_func_80111810` runs them as its fifth, sixth and seventh units (shifts 0x11814 and 0xC28C below, 0x17270 above st00's; the shift is a wrapping `u32`).
The earlier units are unchanged; 322 checks pass in all. This family still does not match as plain C (st00 `docs/hard.md`: 98 to 117 differing lines), so the copies stay FUNCTIONAL.
Hand mutants (15, five per copy), all caught: the class 0x40 `prev` read from class 0x20's copy, the empty-list test `!= 0xFF` -> `!= 0`, the box test's z read from x, the target stride 24 -> 20, the last pad copy dropped.

### 4. The 776 B bouncing-object handler (5-member family): the four ASM copies FUNCTIONAL

`st09:Stg_bounce_update`, `st14:Stg_bounce_update`, `st1a:Stg_bounce_update` and `st1d:Stg_bounce_update` have the asm of `st00:Stg_bounce_update` and the same symbol list (verbatim: `D_80098844` and callees of the main file), so they take the
body unchanged (`D_80098844` is a scalar `u32` in these units, an incomplete array in st00: the scalar form). `st00_Stg_bounce_update` runs the five as units (the literal rows, the 32 flawed models and the 5,000 seeded cases for each; 324,636 checks).
st00's own best match is 764 B against 776 (17 differing lines, `docs/hard.md`); the copies stay FUNCTIONAL. Hand mutants (16, four per copy), all caught: the state-0 speed shift 7 -> 8, the counter 2 -> 3, the 0x400 bounce test read as 0x800, the fall speed's add dropped.

### 5. The families not tried before: 716 B (st0a/st0c/st10/st11), 804 B, 1328 B: still ASM

All three have four members, all `ASM`, in `st0a`, `st0c`, `st10` and `st11` (the first member is st0a's `func_8010B0A8` 716 B, `func_8010A02C` 804 B, `func_801099DC` 1328 B). The 1216, 776 and 700 B families were taken first because they had bodies and tests to copy (items 1 to 4).

* **716 B, `st0a:func_8010B0A8`** (a projectile fired at the player: `func_80031BEC` turn, `Pool_take_class60_actor` object, `func_80030628` probe, `func_80030968` aim, `Pool_take_class80_object` effect): one attempt, 45 min, in the style of its MATCHING sibling `func_8010AF04`. Plain `tools/diff.py` on the built tree:
  **29 differing lines, 720 B against 716**, score 1380 (the first draft was 127 lines and 724 B). What made the figure: the 8-byte copy to `D_800B5274` as `*(StgPos *)&D_800B5274 = pl->pos` with `D_800B5274` a scalar `s16` (the copy's address is then built late in `t0`, as in the target, and the later halfword stores are separate `lui at` stores), `D_800B5276` an `s16 []`
  (an array symbol makes the store a barrier for the `f80` load, which the target keeps after it), `pl->pos.x` and `D_800B51C4[1]` for the player's halfwords, the three scratch stores in the order 5274, 5276, 5278, two separate temporaries for the two angle sums. What is left: the order of the three halfword loads from the actor's +0x198..+0x19C and of the stores into the new object, the place of `move a0,s1` before the probe call and the schedule of the two multiplies in the else branch.
  The permuter (farm, 25 min, 8 cores, 129,386 iterations) reached score 565, but only with a duplicated `if (obj) {...} else {...}` tail and unused temporaries: scheduling devices that the rules of this family exclude, so it was not taken. The source stays `INCLUDE_ASM`; the 29-line form is not kept in the tree (a non-matching C body in the PS1 build changes the payload size and `ST0A.BIN` cannot be packed).
* **804 B, `st0a:func_8010A02C`** (an attack-state step: probe, cooldown, two objects): m2c gives 83 lines with a `goto` and two `func_8002FFC4` calls on object fields; not attempted in the time left (the 716 B attempt above used the box).
* **1328 B, `st0a:func_801099DC`** (m2c 174 lines): not attempted.

Neither is blocked by a missing body or test: both are plain MATCHING candidates for a lane with a fresh time box. The 4 copies of each need only the one body (the symbol shapes of the family are verbatim: `tools/families.py`).

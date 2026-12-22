# m7-exclretry1 r1 (lane3): rows today's census pools excluded as branch-changed

BASE `2a79558a4` (the `git merge --no-edit master` commit; `make check` green on it). Pool: the 27 rows of the brief's `## Retry pool`.
The brief also names `docs/hard/hard-m7-framesib4.md` for the row log; no such file exists on BASE, so every row is logged here.

**Branch-change test** (the brief's, run on each file at BASE): `git diff master <b> -- FILE` non-empty and
`git log --no-merges master..<b> -- FILE` listing a commit, for `b` in decomp, lane4, lane6, swfix and farmhits (lane1's branch:
there is no branch named `lane1`; `~/MML1-farmhits` is lane1's worktree). farmhits changes none of the pool's files.

## Exclusions

| Function | File | Exclusion |
|---|---|---|
| main `func_80015DB4` | `src/main/game_states.c` | not-functional: renamed `Game_step_frame`, MATCHING on BASE (plain C, no `NON_MATCHING` block) |
| main `func_8001DA8C` | `src/main/cd_loader.c` | not-functional: FAKEMATCH on BASE (`FAKEMATCH(parked-const, edited body)`) |
| main `func_800137D4` | `src/main/game.c` | branch-changed: lane4 |
| main `func_800177F8`, `func_800177E0` | `src/main/cd_loader.c` | branch-changed: decomp |
| main `func_8005382C`, `func_80049C54` | `src/main/collide_moji_hud.c` | branch-changed: decomp, lane6 |
| st00 `func_8010F9F4` | `src/ovl/st00/scene_actors.c` | branch-changed: swfix |
| st05 `func_8010B438` | `src/ovl/st05/hoppers_and_offset_actors.c` | branch-changed: swfix |
| st05 `func_8011B534`, `func_8012A16C`, `func_8012114C` | `src/ovl/st05/stage_objects.c` | branch-changed: swfix |
| st06 `func_8011A59C`, `func_8011EEBC` | `src/ovl/st06/flyers_and_routes.c` | branch-changed: swfix |
| st0a `func_80111680` | `src/ovl/st0a/shots_and_particles.c` | branch-changed: swfix |
| st0b `func_8010B118`, `func_8011602C` | `src/ovl/st0b/effects_and_shots.c` | branch-changed: swfix |
| st0d `func_8010BB48` | `src/ovl/st0d/near_actors_and_awards.c` | branch-changed: swfix |
| st13 `func_80103C20` | `src/ovl/st13/stage_entry_and_ruins_foes.c` | branch-changed: swfix |
| st14 `func_8010A02C` | `src/ovl/st14/interactive_and_patrol_actors.c` | branch-changed: swfix |
| st1d `func_8010965C` | `src/ovl/st1d/patrol_actors.c` | branch-changed: swfix |

Free after the test (FUNCTIONAL on BASE, file changed by no branch): main `func_80031D5C`, support `func_801D8490`, st02
`func_80100524`, st00 `func_80114170`, st0c `func_801083C4`, st10 `func_801080E8`.

## Rows worked

**How the figures were measured.** "scratch" = `tools/diff.py --nonmatching` (the unit compiled with `-DNON_MATCHING` into a scratch
object, compared with the expected object by asm-differ's object mode; `--by-name` when the edited file made the ELF stale).
"linked" = the function's `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper removed in the real file, `nice ninja -j16` of the unit's ELF,
then `tools/diff.py` (object mode, relocations resolved through that ELF), the file restored and rebuilt (scratch helper under
`~/.cache/mml-tmp/exclretry1`, deleted at the end). A try is written, measured and reverted unless the row says it was committed.

| Function | Bytes | BASE body | Tries (measured) | Best | Result and lever |
|---|---:|---|---|---|---|
| support `func_801D8490` | 148 | scratch 8 / 250 | main `Game_step_frame`'s tail (a `buffer_index` local, `(D_800A4D40 + i * 0x1000 + 0x1000) - 1`, main's `GameDB` from `include/gamedb.h` in place of the pad-prefixed `SupDB` view): scratch MATCH (by name), then linked `tools/diff.py` MATCH | MATCH | **MATCHING** (`d1fc9abf0`): `make check` green (all 251 files byte-identical); functest `support_Support_draw_frame` PASS (14 checks, rebuilt `make pc`); naming pass `b2e230dbf`. Fix round (`25f8510b6`, exclretry1fix): `D_800A4D40` declared `[2 * 0x1000]` (next label `D_800ACD40`, 0x8000 bytes; `D_800A4F50` at +0x210 is an inner reference from `func_80013FB8`) and `D_80098934` `[1]` in `include/support.h`; the scratchpad byte 0 is written only by `Game_system_init` (= 0), the two frame loops' `xori 1` and the LOGO twins (an objdump scan of all 46 ELFs), so the index is 0 or 1 and head/tail stay inside; linked MATCH again, fixture on buffers 0/1 only (384 cases, last-word cases), PASS 14 checks. Main `func_800137D4` holds the same tail but is excluded (lane4 changes `game.c`). |
| st0c `func_801083C4`, st10 `func_801080E8` (F371, identical bodies) | 260 each | scratch 7 / 35 each (scratch leaves `Stg_effect_bind_pos` unresolved); **linked in place with `Stg_effect_bind_pos` aliased to its `jal` target `func_80047148`: 6 / 30** (the census's start, `hard-m7-union1.md:16-17` and `:81`, six differing lines; reproduced in the fix round on the cited pre-`a102c592f` body) | all r1 tries started from the scratch figure, on the checked-in body (st0c): the 0x08/0x0C word clears as `PS1_SET_BYTE_QUAD` over f08..f0B / f0C..f0F: 7 / 35; the call's argument as `&rec->f00`: 7 / 35; both: 7 / 35; the 16.16 stores as `* 0x10000`: 7 / 35; through a `volatile` view: 10 / 405, 264 B; through an `SVECTOR *` to f180[2]: 7 / 35; an empty `do { } while (0)` after them: 10 / 305. From the linked start (fix round): the committed `PS1_SET_BYTE_QUAD` body in place, aliased the same way: 6 / 30, the same as the cited body; the other r1 forms were not re-measured linked | 6 / 30 linked (7 / 35 scratch) | FUNCTIONAL, body changed (`a102c592f`): the cast word clears become `PS1_SET_BYTE_QUAD` (same 7 / 35 on both, scratch); functests PASS 1,496 checks each; hand mutant (st0c f0E cleared to 1) FAIL 187 of 1,496, restored PASS. The three 16.16 stores after `move a0,s0` use a0 as base where the target uses s0 (register only; `hard-m7-stagerule1.md:196-197` records the permuter exhausted on this family). |
| main `func_80031D5C` | 112 | scratch and linked 8 / 105 | natural two-local form (`d`, `t`, `x`, if / else-if): 22 / 1100, 104 B; the same with `t` assigned apart: 22 / 1100; the last arm as `r = t - 0x1000; if (... >= ...) r = -arg2;`: 22 / 625, 108 B; `r` declared after `d`: 22 / 1100; on the BASE body: `r = arg2` after the subtraction: 9 / 95; `-(s16)arg2`: 11 / 310, 120 B; the `lim` local dropped: 19 / 845, 116 B; a second copy `neg` of arg2: 8 / 105; an early return in the first arm: 8 / 105 | 8 / 105 | FUNCTIONAL. The result sits in a2/a3 where the target keeps it in v1 and negates a2 itself (register allocation only). |
| st00 `func_80114170` | 512 | scratch 6 / 30; background: the existing body is a linked MATCH in place | none: the typed cast-read trial was **not attempted** | none (no typed form written or measured) | FUNCTIONAL; the retry stopped before the per-kind layout investigation, so no typed form has a result. The existing body (a linked MATCH in place, background only) holds refused forms: the cast halfword read-modify-write `*(u16 *)&obj->f2C &= 0xFFF7` and the cast read of +0x2E over the `u32` f2C (D16 / cast-read), and the `(MATRIX *)` view at +0x18 whose `t[]` overlaps f2C..f37. Lever: a kind type with f2C/f2E as halfwords and an honest matrix at +0x18 (ruling (c)); lane6's castread1 logged its st09 twin `func_80118DC0` "layout not established" for the same overlap, and a new region split in `include/ovl/stgrec.h` would clash with swfix's and lane6's region macros. The typed trial is not attempted: the open step is that layout investigation (the f2C/f2E halfword sites at `src/ovl/st00/ruin_objects.c:1936`, `:1967`, `:1973` and the matrix at +0x18). |
| st02 `func_80100524` | 360 | scratch and linked 10 / 650 | the `D_8010A5DC` load placed before the display updates: 24 / 1175, 352 B; after the pointer set: 24 / 1175, 352 B; between the two display stores: 24 / 730; the display updates without the `display_y` pointer: 26 / 790 | 10 / 650 | FUNCTIONAL. The target loads `D_8010A5DC` two slots earlier; the body also keeps refused forms besides the figure (the one-use `display_y` pointer, the cast halfword store at +0x1E over f1C, the `(StgRec *)` view of `StgHdlRec` and its +0x30 word read). |

## Excluded rows measured anyway (the censusnear2 review's seeds; nothing committed)

The review asked for st06 `func_8011A59C` and `func_8011EEBC` from their cited seeds. Their file is branch-changed (swfix's
`ee9c7102a`, `d90e3f5fa`, `35b9c7583`, `b98afa50f` change other functions in it: `func_8011D2B4`..`func_8011D82C`), so a result could
not be committed; they were measured in scratch to settle the seed figures.

| Function | Bytes | Cited seed | Tries (linked) | Best | Result |
|---|---:|---|---|---|---|
| st06 `func_8011A59C` | 572 | `hard-m7-retry43o.md:20`, F1 around the route-cell flag stores, linked 5 / 235 | BASE body: 22 / 340; F1 around `cell->f0F \|= 2`: **5 / 235** (seed reproduced); F1 around `\|= 4` only: 22 / 340; around both: 5 / 235; with the f10 test as `other_cell->f10 < obj->f44`: 5 / 235; `narrow_distance` assigned after the if/else: 25 / 335; assigned in each arm: 5 / 235 | 5 / 235 | excluded (branch-changed). Left: an extra `move v0,a3` before the narrow distance's `sll`, and the f44 / f10 loads in the other order. The body's raw `(u8 *)obj + 0xCC` sub-record views would also need a typed member before any promotion. |
| st06 `func_8011EEBC` | 760 | `hard-m7-retry43o.md:24`, F1 around the random z offset, linked 4 / 310 | BASE body: 4 / 310, 756 / 760 B (censusnear2's 6 / 320 was the scratch mode); the F1 seed: **4 / 310** (reproduced; the F1 changes nothing); the z offset as `((s16)(rnd >> 6)) & 0xF`, `(s16)((rnd >> 6) & 0xF)`, `(((s32)rnd << 16) >> 22) & 0xF`, `(s8)(rnd >> 6) & 0xF`: 4 / 310 each; `(rnd / 64) & 0xF`: 7 / 520, 772 B; `((s16)rnd >> 6) % 16`: 10 / 725, 780 B | 4 / 310 | excluded (branch-changed). The target sign-extends the copied `rand()` word (`sll 16; sra 22`) for the z offset only; every form tried folds to `srl 6`. |

## Carried correction: st0b `func_80117B14` linked comparison

The censusnear2 narrow-`hit` form (player operand first in the x test and the "above" z test, `s16 hit`) was put in place in
`src/ovl/st0b/lake_encounter.c` with its wrapper removed: linked `tools/diff.py` **MATCH** (also with `s8 hit`), and `make check`
with the `s16` form in place: `make check: all 251 files byte-identical (EXEs, payloads, archives)` and `verify: build/us/MML.bin
matches SLUS-00603`. The file was restored afterwards; nothing committed (the width question stays with the user).

## Not attempted

Five of the six free rows were attempted. st00 `func_80114170` (the only free cast-read row) was **not attempted**: no per-kind layout investigation and no typed form (struct work, see its row); the linked MATCH of its existing body is background, not a retry result.

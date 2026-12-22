# Fable pass 11 (m7-fablepass11): seven FUNCTIONAL rows with an experiment-only best or a single pass

BASE `783a264111` (the swfix tip; the Step 0 merge of master brought nothing new). Coder: Claude Fable 5.2, 2026-12-05, 06:44 to
about 09:05 for the rows. "Lines off" is the `tools/diff.py --nonmatching --by-name` count of the body linked in its unit, measured
in MJS on a committed revision with the form applied as a patch in the job's clone only. One function is promoted (1 of 7): F224
`St1a_choose_next_state`, MATCHING at `c71b5dfc3a`. The other six stop on codegen and stay FUNCTIONAL with their bodies unchanged;
the forms that gained are written out below so the next pass can start from them. Every figure names its MJS job.

| Row | Function | Lines off: first build -> best | Minutes | Forms | Result, and why it stops |
|---|---|---|---|---|---|
| F216 | `st17/air_battle_timeline:Stg_spawn_linked_records` | 23 -> 17 (experiment only) | 30 | 10 + 113 + 33, one permuter search | FUNCTIONAL. The pool record and the owner swap `$s0`/`$s1` in every plain form. |
| F224 | `st1a/foe_combat:St1a_choose_next_state` | 27 -> 0 | 35 | 2 batches, 2 trials | **MATCHING** (`c71b5dfc3a`): the flag clear written in each arm of the life choice [M15], the byte pair through `STG_SET_BYTE_PAIR` [M32]. |
| F215 | `st17/point_actors_shots:St17_draw_sphere_quads` | 60 -> 25 (experiment only) | 30 | 1 + 45 + 80 + 28 | FUNCTIONAL. The target ORs a zero register into two packet words; a zero local set before the loop is propagated away, one set inside the loop stays inside it. |
| F099 | `main/memcard_save:Fx_grid_draw` | 112 -> 108 (experiment only) | 25 | 12 + 31 | FUNCTIONAL. Frame 0x48 against 0x50 in all 43 forms: the eight untouched bytes at 0x18(sp) are not reproduced. fablepass7's 24-line form was not rebuilt from its prose (123 lines). |
| F225 | `st1a/foe_combat:Stg_draw_radial_bands` | 112 -> 77 (experiment only) | 30 | 17 + 52 + 78 + 102 | FUNCTIONAL. Size and frame are right from batch 2 on; register choices for the step, the angle and the colour word stay off. |
| F217 | `st19/near_actors_and_gun_foes:St19_step_aim_release_child` | 141 -> 60 (experiment only) | 45 | 40 + 49 + 56 + 48 | FUNCTIONAL. Right size (912 bytes); what remains is the record and its work block in exchanged registers (`$s2`/`$s3`) and the registers of the pitch step. |
| F228 | `st1a/boss_and_shots:St1a_step_spinning_fade` | 22 -> 12 (experiment only) | 35 | 38 + 60 + 48 + 48 + 113 + 50 | FUNCTIONAL. Twelve lines at 304 against 300 bytes, or 16 lines at the right size; the order of the two countdown stores and one load delay slot stay off. |

## What was learned

- **A label with two predecessors stops cse1, and the jump pass removes the label again afterwards (F224, F228).** The same
  statements written in each arm of an if/else ([M15]) keep cse1 from carrying a value across the join: a halfword just stored is
  read back with `lh` instead of being forwarded from its register, `draw + 4` is not folded into a record offset, and a
  `>> 16` then `>> 5` pair stays two shifts. After reload the jump pass cross-jumps the identical arm tails, so the object shows one
  copy. A one-statement `do { } while (0)` and a `volatile` read did not have this effect in F228 (batch 2: 28 to 36 lines).
- **A zero held in a register (F215).** The target keeps `move s7,zero` and ORs `$s7` into 0x3D480040 and 0x4E005F. A local set
  to 0 before the loop is constant-propagated into the loop and only the dead `move` remains (25 lines, 484 against 496 bytes); set
  inside the loop it is rebuilt each pass (500 or 504 bytes, 34 to 40 lines); passed through a parameter or set twice gives the same
  25. Hoisting `c << 16` into a local gives 488 bytes at 34 lines.
- **F099's frame.** The target's frame is 0x50 with nothing stored at 0x18(sp) to 0x1F(sp); 43 forms (the cell index through
  `/`, `%`, a 64-bit product, wider and narrower locals, the start pointer recomputed after the advance) keep 0x48. The division
  result leaves through `mfhi $a3` in the target. The one form with the right size (`start = prim - 10` after the advance, 1040
  bytes) is 153 lines off.
- **F225 facts read from the target** (680 bytes, frame 0x68): `work = record + 0x440` is spilled at 0x18(sp) and reloaded for
  each of the three reads of the word at +0x60; `side = work + slot` is spilled at 0x28(sp); the slot stays in `$fp`; the counter is
  read with `lb` for the window test and with `lbu` and a shift pair after the call; the difference is wide in `$a2`, copied to
  `$s5` for packet word 6, and its `s16` view is in `$a3`; the height is a halfword at 0x20(sp); the three colour bytes are three
  registers; the band counter is set to zero before `work` is computed. The form that gets size and frame right: `u8 band = 0` in
  the declaration, the window test through a signed-byte view (`*(s8 *)&side[0x72]` into an `s32`), the difference from
  `(s8)side[0x72]`, an `s16 step`, three `u8` colour locals set in each arm, the angle through an `s32` temporary copied into an
  `s16` after the colour choice.
- **F216: the permuter's best is not a form we may keep.** The search (25 minutes, 8 cores, base score 606) ended at score 266 by
  wrapping thirty statements of the pool-record block in one `do { } while (0)`. That is not the one-statement F1 device, so it is
  recorded here and not used. Measured in the unit (batch 3) the wrap is 23 lines by name, so the lower score is not a
  nearer body either; of 20 single statements wrapped the same way one gives 17 lines (`pool_rec->pos.y = -0x400;`), the rest 21 to 23.

## Per row

### F216 `Stg_spawn_linked_records` (23 -> 17, experiment only)

- First build: 23 lines, 1092 against 1096 bytes (MJS 261205-064656-0aeff5).
- Batch 1 (261205-065239-55c1c6, 10 forms): the level pointer taken before the pool call, the stock read once into a local, the
  owner's kind read into a local, `pool_rec` reused for the camera and pod records, the three fixed-point words in the target's
  store order. Best 17 lines, but at 1096 against 1104 bytes.
- Batch 2 (261205-071047-833e04, 113 forms): every order of the six zero stores and of the three fixed-point stores that keeps the
  target's store order legal. Best 23.
- Permuter: preparation 261205-073417-d0d704, search 261205-075138-7fa7af (score 606 -> 266, see above).
- Batch 3 (261205-083052-1d38b2, 33 forms): the permuter's wrap and twelve other statement ranges in one `do { } while (0)` (22 or
  23 lines), and each of 20 single statements wrapped alone (17 for the `pos.y` store, 21 for `f04`, else 22 or 23).
- Stop: the register swap between the pool record and the owner.

### F224 `St1a_choose_next_state` (27 -> 0, MATCHING)

- First build: 27 lines (261205-064659-89b7e3). Batches 261205-065149-522829 and 261205-065534-368f82; trials
  261205-065812-9b54ad and 261205-071347-6e1ee1; commit check 261205-073358-c1528a (`make check` exit 0, the linked comparison
  `MATCH`, formlint 5 variants with 0 plain matches and 0 NEEDED without a comment).
- The form: `choice->flags &= ~0x40` written in each arm of the life choice ([M15]: the same statement in each arm, the arms differ
  in what follows), and the state byte pair stored through `STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0)` ([M32]). The three
  `s16` weight locals, the reread of `choice->previous` and the reread of `rec->f09` each carry their NEEDED comment.

### F215 `St17_draw_sphere_quads` (60 -> 25, experiment only)

- First build: 60 lines, 472 against 496 bytes (261205-064701-e2e948).
- 261205-071548-df4956: `u8 i`, the colour byte `c` and a zero local: 25 lines, 484 bytes.
- 261205-073945-e2953d (45 forms of where the zero enters the two words): best 25; `0x2E000000 | (c << 16) | (c << 8) | c` reaches
  492 bytes but 50 to 56 lines.
- 261205-074256-88f4e8 (80 forms: the zero through parameter `a1` or `a2`, a twice-set local, `hi = c << 16` as a local): best 25;
  with `hi`, 488 bytes at 34 lines.
- 261205-075121-fa1db4 (28 forms with the zero set inside the loop): 34 to 40 lines, 500 or 504 bytes. (An earlier submit of this
  batch, 261205-074825-2baf3c, held only the baseline because the generator stopped on a syntax error.)

### F099 `Fx_grid_draw` (112 -> 108, experiment only)

- First build: 112 lines, 1056 against 1040 bytes (261205-064704-e3764c).
- 261205-075742-e12101 (12 forms): fablepass7's form rebuilt from the log's prose: 123 lines at 1036 bytes, so not the 24-line
  form (the sprite packet's tag store after its payload stores was not reproduced); `start = prim - 10` after the advance: 1040
  bytes, 153 lines.
- 261205-080113-2beec5 (31 forms of the cell division and the local types): best 108 at 1052 bytes; every frame 0x48.

### F225 `Stg_draw_radial_bands` (112 -> 77, experiment only)

- First build: 112 lines, 632 against 680 bytes (261205-064706-52a40b).
- 261205-080134-8bfddc (17 forms of a body rewritten from the target): 119 lines at 684 bytes, frame 0x70.
- 261205-080506-3a18c6 (52 forms: the angle's type, the height read first, the window value as a local): 83 lines at 668 bytes;
  a 680-byte form at 93.
- 261205-080952-feb3ee (78 forms: the counter loads swapped, a copy of the difference, the angle through a temporary, the band
  counter zeroed in its declaration): 77 lines at 672 bytes (`s16` angle); 81 at 680 bytes (`s32` angle).
- 261205-081349-ac2f23 (102 forms: packet word 6 from the `s16` step, `rsin` on the temporary, the colour word in two
  statements, three spellings of the second counter read): 96 or worse; the step is then spilled. The three spellings of the read
  give the same code (`lb`).
- Open in the 77-line form: the second counter read is `lb` (target `lbu` and a shift pair), the difference sits in one
  call-saved register (target: `$a2` and a copy in `$s5`), the angle is copied to `$s0` early (target: in `rsin`'s delay slot), the
  colour word is associated as `((b << 16) | 0x2E000000) | (g << 8)` (target: `(b << 16) | ((g << 8) | 0x2E000000)`), and the two
  spill slots at 0x20 and 0x28 are exchanged.

### F217 `St19_step_aim_release_child` (141 -> 60, experiment only)

- First build: 141 lines, 888 against 912 bytes (261205-064709-d00249). astrafar4's 57-line form is not in the tree and was not
  rebuilt from its log; the body was rewritten from the target instead.
- 261205-080723-af06ec (40 forms: the side as `s32`, `u8` or `u32`, an arm local, the spawn test as a `goto` or one condition, the
  joint vector through a byte base or the field, the player position by symbol or through the player record): 117 or 118 lines,
  916 or 920 bytes.
- 261205-082039-39cf6e (49 forms): the target's nesting, with the three short endings as `else` arms (`work->active = 1`,
  `work->delay--`, `rec->f334--`) so they sit at the end of the function; the child read as `PS1_P(StgRec, work->child)` at every
  use with no local; `func_80031BEC` called through a cast that takes a word for its third argument (the callee's declaration
  takes an `s16`, the target passes the word: a diagnostic only, the cast is not a form we may keep without a ruling). 77 lines at
  the right size with a record local, 73 at 908 bytes with the parameter cast at each use.
- 261205-084854-f154df (56 forms): the side as `u8` with the parameter cast at each use: 66 lines, right size. With a record
  local the record sits in two registers (the parameter in `$s0` up to the spawn, the local in `$s3` after it).
- 261205-085945-23ea5d (48 forms): the result of `Bearing_step_pitch` in its own `s32 step` local: 60 lines. The spawn block's
  four work fields read through the record (the target addresses them from the record: 0x34D, 0x34A, 0x34E, 0x310) or through
  the work pointer: the same 60. The pitch as a local of three types and both orders of the sum: 60 or 61.
- Open in the 60-line form: every line is a register difference. The record is in `$s3` and the work pointer in `$s2` (target
  `$s2` and `$s3`); in the pitch block the pitch, the step and the copy are in `$a1`, `$v1`, `$a0` (target `$a0`, `$a1`, `$v1`).
- Stop: the time box's wrap-up. The submit of batch 3 waited about 12 minutes behind another lane's push to the shared MJS
  mirror (08:34 to 08:48), which cost one batch.

### F228 `St1a_step_spinning_fade` (22 -> 12, experiment only)

- First build: 22 lines, score 1650 (261205-064711-2a16ad).
- 261205-073129-c2b44e (38 clamp, order and type forms): 28 to 31. 261205-073651-e16db2 (60 `do { } while (0)` and `volatile`
  forms): 28 to 36.
- 261205-074204-720ca6 (48 forms): `rec->f09++; rec->f6E -= 0x200;` written in each arm of the countdown test (the true arm
  calls `func_800318D8` first): 15 lines at the same size.
- 261205-074644-eb814b (48 forms): the draw pointer set in the arms too: 13 lines, 304 against 300 bytes. `ScaleMatrix` and the
  size load in both arms of the `rec->f03` test give the target's `lh` and `sra 5` but leave a `j`: 21 lines.
- 261205-075115-60f23d (113 forms): 13; a `do { } while (0)` around the shade: 15.
- 261205-075652-9077c5 (50 forms): 12 lines at 304 bytes (the size read in two identical arms, which would need a
  `FAKEMATCH(D12)` marker); 16 lines at the target's 300 bytes.
- Open: the `sb`/`sh` order of the two updates, the `RotMatrixY` argument set-up placed before the five word stores, and
  `lui 0x200` not filling the load delay slot.

# hard.md continued: m7-families12

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families12 (lane 3): the store-order handler's copies, the families11 findings, the next families

Range base: the merge of `master` into `lane3` (`3e8164a1f`; `make check` byte-identical). The merge had conflicts in `docs/claims.md`, `docs/naming.md`
(both sides kept), `docs/commands.md` (the functest_farm row with the Servbot-tag sentence added), `tools/pc/functest_farm.py` (`Run` takes `tag`, keeps
the class-level `run_prefix`/`key_prefix`/`job_name`, `job_key` uses `tagged_key`) and `src/ovl/st12/near_actor_modes.c` (decomp's sweep85 version of the
formlint comments taken, the same findings).

### Done

| Item | Result | Commit |
|---|---|---|
| the 12-store init handler's other six copies (st1b `func_8010A074`, st0c `func_80109668`, st19 `func_8010B340`, st08 `func_8010AD94`, st06 `func_8011F988`, st12 `func_80106C1C`) | the plain statement order of `f13884e7`, the comment removed; byte-identical in every overlay; formlint clean | `fae852be3` |
| formlint findings of families11 (`st03:func_80106880`, `st09:func_80101C3C`, `st09:func_80111650`) | `PLAIN MATCHES` applied (`frames` `u32`, four casts), each `NEEDED` site commented with its figures | `e1dfd7611` |
| 568 B x3 (`st05:func_8012A3A8`, copies `st06:func_8011A7D8`, `st08:func_8010F900`) | MATCHING; `StgSubCC` gained `f0F`/`f10`/`f14` | `7eb1706e2` (st05), `9aeceffe9` (copies) |

Forms found on the way (3A8): the direction byte is an `s16` local (an `s32` or `u8` one gives `andi`/no copy: the asm has `move v1,s1` before the
compares); the two cell coordinates are `(a->pos.x >> 9) + 0x40` in a local, stored as `cx + 1` / `cx` in the two arms (the permuter found the shared
`+ 0x40` temp; `cx + 0x41` / `cx + 0x40` merges the two stores and is 12 B short); the result is a flag `ok` set to 0 in the failing arms. st06's caller
declares `s16 func_8011A7D8(StgRec *, StgRec *)`, so the st06 copy returns `s16` (still byte-identical); st08's and st05's return `s32`.
`tools/family_apply.py` copied the wrong text (the function after it) for this source because the `StgBox` typedef and a prototype sit between the
function and the next one; the two copies were applied by hand.

### Not converted

- **572 B x3 (`st05:func_8012A16C`, copies `st06:func_8011A59C`, `st08:func_8010F6C4`)**: the two-record test (direction bytes `padD8[1]`/`padD8[0]` of both
  records into a mask, the cell coordinate `>> 9` of `pos.z` or `pos.x` by bit 0 of the mask, a `+ 1` per record when its heading bits say so, then the
  distance `lim` and the signed `t`, and a 3-field update of the `0xCC` sub-record). Best form: a draft of the same size, 572 B, 34 differing lines, score
  405, every difference a register naming or the order of two loads (`mflo` twice, `lh 0x10` / `lh 0x44`). What the draft needed: `m` an `s16` local (the
  target keeps `move a3,a0`, the copy an `s16` makes; an `s32` `m` has none), the cell `ca` an `s16`, the `+ 0x40` cell as `ax + 0x40` /
  `ax + 0x41` with `ax` a separate local. What is left: the target allocates `ax` -> t2, `ca` -> t3, `cb` -> a2, `m` -> a3, `sub` -> t1 and the draft
  has them one place rotated (a2, t2, a3, t1, t3), and the signed product `t` is `mflo`'d twice. Declaration-order search (30 orders): scores 750 / 765
  only. Farm permuter, three 20-minute runs (about 145,000 iterations each, on white-box / big-box): the best scores (570, 365, 260) all rest on a
  device (`new_var = sub;`, a `volatile` return type, an `if (t)` around the stores), none a plain form. Left as ASM; the draft is not kept in the tree.
  The m2c output has `goto`s for the `+ 1` arms; the form above is the plain one.

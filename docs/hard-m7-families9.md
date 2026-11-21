# hard.md continued: m7-families9

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families9 (lane 3): the open families, continued

Base `584bdafb` (lane3 tip at the start, master already merged; `make check` byte-identical).

### 1. The five "apply" families (a MATCHING member already existed)

`tools/family_apply.py` skips `st03` by default ("another lane's files"); no claim in `docs/claims.md` holds `st03` any more, so the three
families whose only ASM copy is in `st03` were applied with `--skip ""`. All five copies are byte-identical.

| Family | Source | Copy |
|---|---|---|
| 820 B | `st05:func_80107FF0` | `st03:func_80105360` |
| 308 B | `st05:func_8012356C` | `st03:func_80111070` |
| 432 B | `st05:func_801245DC` | `st03:func_80112448` |
| 968 B | `st09:func_80107334` | `st1d:func_80107AF0` |
| 576 B | `st09:func_80102F30` | `st1d:func_80105060` |

The 820 B source carried two `formlint` PLAIN MATCHES (`(u16)` casts of the child position) and an uncommented NEEDED site (the link reread from
`sub->u38.link`: a local copy gives 752 B against 820 B, 47 differing lines); both were fixed in the source and the copy. The extentlint shift
casts in that function came with the touch.

### 2. The 544 B family (`st0a:Stg_turning_actor_throw_fragments`, copies in `st0c`, `st10`, `st11`)

An actor step that throws two fragments. m2c's goto form is the clue: `func_8002FFC4` is called from **four** sites (two arms of the height, each with
its two side offsets), the compiler cross-jumps their tail. Written with one call and a computed offset it is 512 B; with the offset as a ternary
argument 540 B. What matched: four explicit calls, the height as an `s16` local (`y = vy + 0x22`, then `f66`, `pos.y`, `f20`), a `do { } while (--i >= 0)`
loop on an `s8` counter (the `for` form hoists `i - 1` into the delay slot of the pool-null test). The fragment's `pos` / `fix` words go through
`StgMove` so the 12-byte `fix` argument of `func_8002FFC4` is a real object (extentlint).

### 3. The 180 B family (`st0a:Stg_homing_orb_fade`, copies in `st0b`, `st17`, `st19`)

Matched after a farm permuter run (10 min, 94,463 iterations) showed the right operand order: the colour word is
`0x2E000000 | (c << 16) | ((g & 0xFF) << 8) | c` with `c` a `u8` and `g` an `s32` masked where it is used. As a `u8`, `g` makes gcc fold
`0xE0 - x` into `-0x20 - x` (a different `li`); as an `s32` masked at the definition the order of the shifts changes.

### 4. Not matched

- **720 B family (`st05:func_801214A0`, `st06:func_8011CBE4`, `st08:func_8010A148`)**: a spawn-speed ramp with a table row at `fCC + fDA * 8`.
  The honest draft is 700 B against 720 B, 119 differing lines (the target copies the parameter to `a2` and reads the record through it, and keeps the
  table pointer in another register). Farm permuter, 30 min, 166,695 iterations: best score 2295 (the draft scores 3060); no match.
- **456 B family (`st05:func_8012114C`)**: draft at 16 differing lines (score 330; `x` and `z` swapped between `t0` and `a3`, and the `-0x41` /
  `* 2` arm ordered differently). The hand moves (a `u8` direction, a `u8` bit, `s16` for both cell coordinates, the table word read through the
  `+0xCC` pointer, no `row` local) took it from 65 lines to 16. Two farm permuter runs (20 min each, 116,169 and 121,321 iterations) reached scores 455 and 130 (the draft: 330); the
  130 source only gets there with two throwaway temporaries (`new_var = s[0xC] >> 1` and `new_var2 = 0x41`, a scheduling device) and still does not
  match, so nothing was applied.
- **260 B family (`st0a:func_8010B444`, copies in `st0c`, `st10`)**: a spawner step modelled on its sibling `func_8010A5B0`. Six differing lines
  (score 30): the target stores the three `<< 16` words through `s0` where the draft uses `a0` (the call argument). Hand variants (if/else against
  early return, a `SVECTOR *` local, a separate `u8 *` local for the call argument, store orders, a `u8 *` parameter) leave it at 6 lines or make it
  worse (a `u8 *` parameter: 272 B against 260 B); the farm permuter (10 min, 71,947 iterations) found nothing under 30.
- **948 B pair (`st05:func_80115430`, `func_801157E4`)**: a state switch whose cases jump into each other (`case 0` falls into the arm of `case 3`);
  m2c's output has seven `goto`s and a duplicated tail. Not attempted.
- **572 B x3 (`st05:func_8012A16C`)**: 17 locals, the sign-conditional arm duplicated; not attempted.

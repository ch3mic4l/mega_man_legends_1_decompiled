# m7-sweep80 (decomp lane, r1): hard log

Range base `cc4029f3` (the merge of master, `make check` green). Addendum 1 (the sweep79 review) first: `func_8010B988`'s pointer to +0x1D8 is now the state timer record
(`StgTmr`, set up front like `group`, as `func_8010BAEC` and `func_8010C070` do; byte-identical), and `func_80107334`'s `s16 slot` comment says the width is recovered
from the asm's sign-extensions (Addendum 2, the user's ruling: a narrow counter is MATCHING when the asm shows that width).

## The walks (`tools/pc/swalk.sh N SEED 60000 1500`, 5 at a time under nice, seeds 9 to 12)

The 25 stages 1-8, 10-13, 15-19, 21-25, 27, 28, 30 (100 walks), then stage 29 (seeds 9, 11, 12 and the re-walk of seed 5).

| stages | seeds | result |
|---|---|---|
| 1, 2, 4-8, 10-13, 15-17, 22-24, 28, 30 (19 stages, 76 walks) | 9-12 | **60,000 frames reached** in all |
| 3 (10, 12), 18 (10, 12), 21 (10, 12), 27 (12) | | stopped at `main:Actor_action_leap_sideways` (644 B): **converted MATCHING** (below); all seven re-walked: 60,000 frames |
| 19 (10), 29 (10) | | stopped at `main:Actor_action_step_ledge` (864 B): not converted (below) |
| 25 (9, 10, 11, 12) | | stopped at `st19:Stg_entry_setup` (436 B): not converted (below) |
| 29 (5, 9, 11, 12) | | stopped at `st1d:func_8010E384` (272 B): made FUNCTIONAL (below); the re-walk then stops elsewhere (end of this file) |
| the other walks of 3, 18, 19, 21, 27 (seeds 9, 11, ...) | | 60,000 frames reached |

Why three new stops: the device audit (`docs/hard-dwaudit.md`, m7-dwaudit2) sent `Actor_action_leap_sideways`, `Actor_action_step_ledge` and `st19:Stg_entry_setup` back to `INCLUDE_ASM` because each matched only with
a `do { } while (0)`; the walks of sweeps 78/79 passed them as C, these walks reach them as asm again.

## Conversions

- `main:Actor_action_leap_sideways` (644 B, MATCHING, `932e68e2`): the device wrapped the `+0x48` store of phase 4 (`vz = +-0xC0` from the side byte `+0xB`). Written as the store in each arm of the side test
  (`if (rec[0xB] != 0) +0x48 = 0xC0; else = -0xC0;`) it matches with no wrapper, 0 differing lines (formlint: `anim_end` widened to s32; extentlint: the function's byte-view lines tagged).
- `st00:Stg_turn_pick_weighted` (204 B, MATCHING, `c0c6179f`): the search for the first running sum the nibble does not exceed was a `loop:` / `goto done` inside a `do { } while (0)`. A plain `for (; i < 4; i++) { sum += D_8011BF04[i]; if (nib < sum) break; }` matches
  (0 differing lines); the two `s16` counters are NEEDED (formlint: s32 gives 9 and 18 differing lines; the asm sign-extends after every step), commented.
- `st1d:func_8010E384` (272 B, **FUNCTIONAL**, `49d47aef`, functest `st1d_Stg_state_tint_step`): the stage 29 stop. The farm permuter (90 min, 8 cores; the job waited 37 min behind other lanes' function tests) ended with best score 105, a
  form that needs scratch locals (`new_var2`, `new_var3` reuse of a pointer): not an honest form, so the C stays the 12-differing-line near-match under `NON_MATCHING`. The functest: 7 literal rows, 2,000 seeded cases (kind, state, counter and the three colour bytes biased to their edges, a
  handler scenario that rewrites some of them), the asm as a register model over the same image, the four table handlers of the test installed through the R4 table, and 19 model-only flaws (each differs from the asm on at least three cases).
  Hand mutants of the C (each rebuilt and run): `>= 0x10` -> `> 0x10`, red step 3, bit 15 kept, the limit byte compared unsigned, kind 3, no green step, green shift 4, red unmasked, handler index from +0xB: all nine fail.
  (A mutant that only drops the third colour byte's clearing in the counting arm was not applied: its sed did not match.)

## Not converted

| function | size | state | what differs / tried |
|---|---|---|---|
| `main:Actor_action_step_ledge` | 864 B | INCLUDE_ASM; plain form 9 differing lines | the device wrapped the inner `if (pad & +0x124)`; without it the compare `gap >= 0 ? gap < 0x20 : floor - height < 0x20` branches the other way (`bnez` to the body then `j else` in the target; `beqz` to the else then `j body` ours). `if (gap < 0) gap = floor - height; if (gap < 0x20)` is worse (32 lines, 848 B). The farm permuter (60 min) **gave no result**: the job was still queued behind other lanes' jobs at the tool's deadline (exit 2). Stops stage 19 seed 10 and stage 29 seeds 6, 10. |
| `st19:Stg_entry_setup` | 436 B | INCLUDE_ASM; plain form 15 differing lines, 440 B | the switch on `D_800C1B61[0]` (cases 0, 3, default): without the dead `do { } while (0)` after case 0's `break` the player pointer `pl` (`D_800B51B0`) is rematerialised at each use (`a0`, and a `lui at` for case 3's `f44E` since the address folds with `D_800B55FE`) instead of one saved register (`s0`) held across the `func_8001DA8C` call. Tried: if/else (424 B, 22 lines), default-first case order (432 B, 19 lines). The farm permuter (60 min): no result, the job never left the queue (exit 2). Stops stage 25 seeds 9-12. |
| `st07:Title_step_intro_load` | 556 B | INCLUDE_ASM; plain form 20 differing lines, same size | the device wrapped the halfword copy in the title records' copy loop; without it cc1 hoists the two `lhu` loads above the first byte store (the target interleaves load and store: lbu, sb, lhu, sh, lhu, sh). A struct-typed loop (`TitleRec` / `TitleSrc` rows, one pointer-free form) is 528 B, 42 lines. Stops stage 29 seeds 5, 11, 12. |
| `main:func_80046438` (400 B), `func_800465C8` (388 B) | | INCLUDE_ASM; plain form 12 / 13 differing lines, 4 B short | the speed update `if` (device wrapper in the old form): compound assignments (`+=`) for the two stores do not change it. The target loads the halfword +0x3A after the `subu` of `floor - lim` (with a load-delay `nop`), ours hoists it above the `addiu` of `lim + 1`. Stops stage 29 seeds 7, 8 (`func_80046438`). |

Stage 29 after `func_8010E384` (seeds 5-12, 60,000 frames): seed 9 reaches 60,000; the others stop at `Actor_action_step_ledge` (6, 10), `st07:Title_step_intro_load` (5, 11, 12) and `main:func_80046438` (7, 8): each of them a function the device audit
sent back to `INCLUDE_ASM` (`docs/hard-dwaudit.md`), reached now that the audit made them asm again. They are the next tasks (honest forms, or FUNCTIONAL with functests).

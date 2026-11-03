# m7-lockmask1: the 2026-11-03 rulings and parked-mask FUNCTIONAL retries (r1)

Base `10de11cea`. Part A applied the `lock_clear` mask-local ruling (a named non-const `s32 lock_clear = ~2;`, set once,
when the asm holds -3 in its own register for several masked stores). Part B demoted st1d `Stg_entry_setup` to FUNCTIONAL
(the F354 early pointer was refused). Part C retried FUNCTIONALs whose hard notes say they match only with a parked mask or
constant. Only the exact Part A form was used. Files that another lane changes (`git diff --name-only master...<branch> -- src
tools` for farmhits, lane3, lane4, lane6 and decomp) were skipped, and the check was repeated before each commit.

## Results

| overlay | function | result | note |
|---|---|---|---|
| st08 | `func_801082F0` | MATCHING (Part A) | `lock_clear` for the three `& ~2` sites |
| st1a | `func_80105DD8` | FUNCTIONAL (r1 fix) | matched with `lock_clear` (Part A), but the +0x54 word is read through a cast over `s16 f54`/`f56` (refused 11-03); typing it needs a union over thousands of halfword users, so demoted, device C kept, no functest |
| st1a | `func_8010693C` | MATCHING (Part A) | `lock_clear` for the player and f24 clears |
| st1a | `func_8010441C` | MATCHING (Part C) | the parked `mask = ~2` of smallasm2 / mainrule1: `li -3` in a delay slot, two `and` + `sb`; functest PASS |
| st1d | `Stg_entry_setup` | FUNCTIONAL (Part B) | device C kept, no new functest (devicelint-sweep rule) |
| st16 | `func_80100A7C` | FUNCTIONAL, unchanged | needs a D7 form, outside the ruling (brief) |

## Not retried

| overlay | function | reason |
|---|---|---|
| st16 | `func_801003D8` | already MATCHING (`0ada0a8a6`) |
| st06 | `func_801045B4`, `func_801054A8` | already MATCHING (`s32 mask = ~2;`) |
| st08 | `func_80108D18` | already MATCHING |
| st15 | `func_801003A0` | file busy (other lane) |
| st1e | `func_801003A0`, `func_80100D84` | file busy |
| st1a | `func_8011BC80` (`text_80117BCC.c`), `func_8010160C` (`text.c`) | file busy |
| st02 | `func_80100B6C` | file busy; also an unexplained store order (a device beyond the ruling) |
| st17 | `func_80118578`, `func_8010A7E4`, `func_80113234`, `func_801136C4` | files busy (lane4) |
| st1a | `func_801066A0` | its recorded device is an empty do/while around the stores (hard-dwaudit), not a mask local: refused |
| main | `func_80063C30` | frame / `lui`+`lb` scheduling, not a mask form |
| st09 | `func_801088B0` | store order, not a mask form |
| st1d | `func_80102B54` | index recompute, not a mask form |

No new form was found that needs a ruling.

## r1 fix (review m7-lockmask1)

The review refused st1a `func_80105DD8`'s cast word read `*(u32 *)((u8 *)rec + 0x54)` (11-03 ruling: type the field).
`StgRec` declares `s16 f54; s16 f56;` there, with thousands of `->f54`/`->f56` halfword uses across the stage files, far over
the brief's ~15-user limit for a named union, so the function went back to FUNCTIONAL (option 2). The other lockmask1
MATCHINGs (st08 `func_801082F0`, st1a `func_8010693C`, `func_8010441C`) have no `*(u32 *)` cast read.

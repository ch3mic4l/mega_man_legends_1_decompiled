# m7-solsw28 r1: FUNCTIONAL to MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw28`.
Result: **0 promoted / 5 misses / 12 untried**. All 17 functions were scored;
"untried" means measured and screened without compiling a fresh source form.
All production files and fixtures remain identical to the base. No compiler
settings, claims, queues, farm jobs or PC tests were changed or run.

The configured compiler is the overlay `-G0` pipeline. `make expected` supplied
this worktree's expected objects. The sandbox killed the vintage cc1 with
SIGSYS; the same compiler ran successfully with execution permission. No compiler
or build-tool workaround was committed. No permuter was used.

## Fresh retry measurements

For the first four rows, figures are strict differing lines / score / compiled
bytes, with `diff.py --nonmatching --by-name` used for BOTH the unchanged baseline
and candidate while the normal matching ELF was stale after a scratch source edit.
They are search figures, not linked-MATCH evidence. Each candidate was restored
immediately after measurement. The fifth row was also remeasured after rebuilding
the normal overlay and has the same address-aware result.

| Function | Same-mode baseline | Fresh form | Candidate | Outcome |
| --- | --- | --- | --- | --- |
| st1a `func_80121ED4` | 22 / 1650 / 300 B | Direct record matrix-word stores, existing typed draw view for matrix/depth/color, upper-then-lower clamp. A second probe also used an unsigned halfword update and signed shade local with unsigned shifts. | Both 28 / 1808 / 292 B; original 300 B | Miss. Compiler folds the draw base back into the record, drops one saved register, and retains clamp/shift differences. Both discarded. |
| st03 `func_8011137C` | 23 / 1203 / 428 B | Reuse `facing` for its updated facing after the old value is consumed; promote the independently reloaded heading to s32. Keep the route accesses and calls. | 40 / 1932 / 404 B; original 424 B | Miss. Frame falls from 0x48 to 0x28, and heading/branch registers still differ. No frame padding added. |
| st1a `func_80121968` | 43 / 2315 / 680 B | Group the independent f44/f46/f48 velocity updates in the alternate-kind arm; use direct signed halfword products (the product of two s16 values fits s32). | 34 / 1650 / 680 B; original 684 B | Miss. Matrix address construction and alternate-kind position/load scheduling remain. The closer scratch body was not retained. |
| st1a `func_80121C14` | 49 / 2306 / 704 B | Direct position fields plus a 16-byte scale slot, comparing the initializer sibling's original scale-vector interval at sp+0x10..0x1f. | 48 / 2033 / 704 B; original 704 B | Miss. Frame becomes the original 0x40, but velocity/position, matrix-base and clamp instructions still differ. The frame interpretation is a question below; no slot was committed. |
| st1a `func_801226E4` | 91 / 5016 / 900 B | Duplicate the motion tail in the existing age < 10 and age < 60 arms; pair each current/saved coordinate store; typed fixed-history copy; initialize only the two vector pad halfwords before their helper calls. | 77 / 4417 / 884 B; original 832 B | Miss, confirmed with a rebuilt matching ELF and normal address-aware diff. Vector/helper scheduling, target reloads and position-tail instructions remain. Pads stayed defined; no unassigned local read was tried. |

The applicable openings were the 2026-11-01 independent-store ruling,
2026-11-02 independent-field reorder / consumed-local reuse / arm duplication,
and the single-sibling frame requirement. Existing typed matrix/depth/color and
route views retained their real layouts. None of these probes reached MATCH.

## Normal address-aware pool census and screening

These are the initial `diff.py FUNC --nonmatching --unit UNIT` results against
the fresh matching ELF. Sizes are C / original bytes. The requested never-tried
list was considered before the three remaining retry rows; its known one-use
pointer and frame exclusions were screened before fresh edits.

| Function | Lines / score; bytes | Result and prior evidence |
| --- | --- | --- |
| st19 `func_80113048` | 1 / 5; 236 / 236 | Untried. Early +0x4e0 pointer has one final pass across opaque calls, D7. `hard-m7-stageasm47.md`, `hard-m7-stagerule1.md`; original body inspected. |
| st19 `func_80113930` | 1 / 5; 180 / 180 | Untried. One +0x4e0 pass after animation setup, D7. `hard-m7-devsweep2.md`, `hard-m7-stageasm37.md`; no second field was invented. |
| st1a `func_80122DEC` | 8 / 40; 436 / 436 | Untried. Four product results use v0 instead of t2. `hard-m7-stageasm42.md` r2 already covers component/product locals, widths, cached count and endpoint pointers; its signature-changing and empty-block hits were refused. `hard-m7-families10.md`, `hard-m7-swfixst1b.md` concur. Those forms were not repeated. |
| st1a `func_80122FA0` | 8 / 40; 436 / 436 | Untried. Same family and exhausted legal forms as DEC. No new match to port. |
| st19 `func_80113460` | 12 / 539; 120 / 132 | Untried. The final-use sub-record address already removes D7; the logged zero restores the single-use saved pointer. `hard-m7-devsweep2.md`, `hard-m7-farmhits25.md`. The early-load ruling applies to loads, not this address. |
| st1a `func_80122268` | 13 / 205; 480 / 480 | Untried. Frame 0x18 versus 0x40, unused sp+0x10..0x37. `hard-m7-singlerule1.md` and `hard-m7-stagesingle4.md` identify only the refused union of two sibling intervals. No pad or repeated frame form. |
| st1a `func_80121ED4` | 22 / 1650; 300 / 300 | Fresh miss above. Prior `hard-m7-smallasm2.md`, `hard-m7-stageasm24.md`, `hard-m7-swfixst1a.md` read; no raw held base or reload boundary was promoted. |
| st03 `func_8011137C` | 25 / 1213; 428 / 424 | Fresh miss above. Prior `hard-m7-stagefam5.md` and `hard-m7-stagerule1.md` read; preserved full-width heading-gap arithmetic. |
| st1a `func_80121968` | 52 / 2370; 680 / 684 | Fresh miss above. `hard-m7-swfixst1b.md` records copy/matrix/width searches; the new probe grouped complete independent velocity updates rather than carrying a load across an unrelated store. |
| st1a `func_80121C14` | 56 / 2356; 704 / 704 | Fresh miss above. Prior `hard-m7-swfixst1b.md` and `hard-m7-stageasm42.md` read. No dead low-halfword position store was added to reproduce the original temporary store. |
| shl_06 `func_800D8854` | 50 / 2836; 544 / 536 | Untried. Original aim lives at sp+0x18 in a 0x60 frame; scalar C has a 0x28 frame. `.team/prior/hard-m7-solsw14.md`, `hard-m7-stageasm54.md`, `hard-m7-leftover1.md` already cover RNG/width probes and reject the unsupported aggregate. No new matching frame source. |
| st03 `Stg_intro_step` | 50 / 1073; 440 / 472 | Untried. Known exact form requires an always-zero s16 turn local; `hard-m7-stagerule1.md`, `hard-m7-famport3.md`. No named-constant exception for arithmetic noise. |
| st1a `func_80120950` | 75 / 4176; 728 / 772 | Untried. `hard-m7-stagebig1.md` / `hard-m7-stagefam5.md` identify a 44-byte frame deficit and only frame-shaping forms. No related original sibling covering the complete deficit was established. |
| st1a `func_801226E4` | 91 / 5016; 900 / 832 | Fresh miss above. `hard-m7-sw29.md` identified duplicated motion arms, now permitted by the later ruling; `hard-m7-ovlbig3.md` established the defined vector pads and callback-sensitive age behavior. |
| st05 `func_8010CE38` | MATCH; 396 / 396 | Untried retry. Still has one saved tail-field use across calls. `hard-m7-retry4a.md` and `.team/prior/hard-m7-solsw21.md` reject the casted helper pass as a second typed use. Remains FUNCTIONAL despite zero diff. |
| st05 `func_8010E73C` | 38 / 704; 540 / 552 | Untried retry. Single-use wait-table address survives rand. Explicitly refused by the 2026-11-03 retry7c ruling; `hard-m7-retry4a.md`, `.team/prior/hard-m7-solsw4.md`. |
| st1b `Stg_intro_step` | 50 / 1073; 440 / 472 | Untried retry. Same family as st03 F060; `.team/prior/hard-m7-solsw21.md` records the always-zero turn device. No exact form to port. |

## Family scope

Fresh `tools/families.py --json` finds these pool-related families. No member was
promoted, so no family port was made. Members outside the pool remain untouched.

| Bytes | In pool | Other copies |
| --- | --- | --- |
| 236 | st19 `func_80113048` | st19 `func_80114CC0` |
| 424 | st03 `func_8011137C` | st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b `func_8010A380` |
| 436 | st1a `func_80122DEC`, `func_80122FA0` | none |
| 472 | st03 `Stg_intro_step`, st1b `Stg_intro_step` | st08 `func_80108D18`, st10 `Stg_intro_step`, st12 `func_80105DA0`, st13 `func_80110E1C` |
| 552 | st05 `func_8010E73C` | st03 `func_80108EC0`, st04 `func_80103498`, st06 `func_8010A684`, st08 `func_80103ED0`, st0a `func_80105D54`, st0b `func_801085DC`, st0c `func_80103FF4`, st0d `func_80106708`, st0f `func_801022B0`, st10 `func_80103674`, st11 `func_80102930`, st12 `func_80102E44`, st13 `func_8010A250`, st19 `func_801021B0`, st1a `func_8010A87C`, st1b `func_80103820`, st1c `func_80101724` |
| 772 | st1a `func_80120950` | st03 `func_801125F8`, st05 `func_8012478C`, st0e `func_8010714C`, st14 `func_801115E0` |

## Question for a future retry

Would the same-handler initializer `func_80121968`'s original live VECTOR at
sp+0x10..0x1f justify the entire unused interval at those offsets in
`func_80121C14`, under the single-related-sibling frame ruling? The scratch form
has the original frame but remains 48 lines off. No approval is needed for this
attempt: the candidate was discarded, and no uncertain form was promoted.

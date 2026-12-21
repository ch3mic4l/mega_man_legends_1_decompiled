# m7-cgenfam1 r1: codegen families (lane6)

Eight FUNCTIONAL families from `tools/families.py`, every copy codegen-blocked. BASE is merge commit `f499d6c87`. Nothing matched, so no
member was promoted. Comparison modes (m7-lane6fix1 r1, review P2): **linked** = `tools/diff.py FUNC --unit U --nonmatching` against a
current linked ELF (`ninja: no work to do` first; the verdict carries no `by name` tag), **by name** = `--by-name --nonmatching` on the edited
file, **permuter** = the permuter's own score (not a `tools/diff.py` line count). The stock table was re-measured linked on 2026-11-20 at
`19fbeb469`, the measurement revision. Game files did change between BASE and it (`34da81314` changed
`src/main/request_screen_fx.c` and its functest, `0908fedfa` added and registered that function's clear fixture), but the retry overlay sources
measured here are unchanged since BASE. The hand-trial table is by name, measured during the task; its two seed forms (the ones sent
to the permuter) were re-measured linked from the permuter's `base.c` (column "linked"). swfix's
permsweep1 had no hit on any member while this ran (`permsweep1-results.tsv` had no score for these rows, and `permsweep1-hits.tsv` did not exist).

## Stock state of every member (BASE, linked)

| Family | Member: differing lines / score / bytes |
|---|---|
| 1216 x7 (F157) | st00, st09, st13, st1a, st1d 105 / 3746 / 1216; st0e, st14 82 / 3090 / 1216 |
| 932 x5 | st09 151 / 6557 / 892:932; st0e, st14 151 / 6562 / 892:932; st13, st1a 145 / 6532 / 892:932 |
| 424 x8 (F129) | st03, st0c, st12, st1b 24 / 1208 / 428:424; st19 25 / 1213; st06 30 / 1493 / 420:424; st05 45 / 1957 / 436:424; st08 41 / 1937 / 436:424 |
| 764 x4 (F342) | st17 86 / 2153; st19 106 / 2315; st0a, st0b 110 / 2340 (all 764 B) |
| 668 x4 | st17, st19 94 / 3249 / 676:668; st0a, st0b 164 / 11095 / 656:668 |
| 864 x3 | st14 71 / 2561; st1a 92 / 2726; st0e 93 / 2731 (all 828:864) |
| 720 x3 (verbatim) | st05, st06, st08 59 / 2175 / 716:720 |
| 700 x3 (verbatim) | **st13 `func_80108090` 18 / 95 / 700:700** (s1/s2 swap only); st0e, st14 100 / 4221 / 688:700 |

## Hand trials (measured, by name)

Prior measurement (review P3): the st03 "`facing` reused" row is not a new trial. It is st12's recorded V6 form
(`docs/hard/hard-m7-framesib2.md:16`: 17 lines, score 1360, 428/424 B, by name) applied to st03 to verify the permuter seed, and it gave the same
figures. The three rows "that form with `s32 facing`, `s32 heading`, or both" also fall inside framesib2's "all 26 type mixes of
facing/heading/value" on st12, so they are re-measurements too. New trials: 424 B 3 forms (`s32 h`, `s16 h`, `value` copy), 720 B 2 forms,
700 B 13 forms; re-measurements: 424 B 4 forms (the seed verification and the three type mixes).

| Family | Member | Form | Result (by name) | Linked |
|---|---|---|---|---|
| 424 | st03 `func_8011137C` | a separate `s32 h` for the reloaded heading (the arms and the snap store) | 39 / 1467, 404:424 (frame 0x28 against 0x48) | |
| 424 | st03 | the same as `s16 h` | 19 / 1183, 428:424 | |
| 424 | st03 | `facing` reused for the reloaded heading (st12's recorded 17-line form from `docs/hard/hard-m7-framesib2.md:16`; seed verification, not a new trial) | 17 / 1360, 428:424 | 18 / 1365, 428:424 (seed of `ol1j89dj`, `ol22p83d`) |
| 424 | st03 | that form with `s32 facing`, `s32 heading`, or both | 39 / 1665; 22 / 1400; 39 / 1665 | |
| 424 | st03 | `s32 value = facing;` copied in each arm after the reload, snap store `= value` | 39 / 1665, frame 0x20 (cse folds the copy) | |
| 720 | st08 `func_8010A148` | dx computed and made absolute before dz; `row[2]` read after dz and masked with 0xE0 at each test | 101 / 1870, 708:720 | |
| 720 | st08 | plus an early `pos_z` local; declarations in the asm's load order; `&row_base[fDA * 8]` | 100 / 1675, 712:720 (stock 59 / 2175, 716:720: more differing lines, but the score improved from 2175 to 1675): only register renames remain after the prologue (obj in a2 through `move a2,a0`, `sub` formed first) | 100 / 1675, 712:720 (seed of `ol4wkrqc`, `ol5foeu3`) |
| 700 | st13 `func_80108090` | `row` declared first | 22 / 381 | |
| 700 | st13 | `flags` declared first | 21 / 376 | |
| 700 | st13 | `skip` as s32 / u8 / s16 | 25 / 1640; 18 / 1460; 18 / 95 | |
| 700 | st13 | `row` assigned after the declarations; `if (skip)`; a `u8 kind` local; a `void *` parameter in place of `u32 table` | 18 / 95 each | |
| 700 | st13 | a `for` loop with a `break` | 69 / 1329, 668:700 | |
| 700 | st13 | `skip == 1` test; `skip = 0` moved into the 0x60 arm | 25 / 435; 22 / 270 | |
| 700 | st13 | flag words read as `rec->f2C/f30/f34` (no `StgSpawnFlags2C` view) | 24 / 341 | |

Findings:
- **424:** the target loads the reloaded heading once (`lh`) and copies it (`move a1,a0`). Every s16 form loads it twice (`lhu` for the
  narrow store, `lh` for the compare). Every form that avoids the `lhu` also loses the 0x48 frame, so the frame and the narrow reload
  seem to have one cause. The st03 17-line form went to the permuter: jobs `ol1j89dj`, `ol22p83d`.
- **720:** the new order (abs dx before dz, mode masked late) removes every structural difference after the prologue. What is left is
  register allocation from the first block. That form went to the permuter: `ol4wkrqc`, `ol5foeu3`.
- **700:** st13 is closest to a match: only s1 (row) and s2 (skip latch) are swapped. No declaration order, type, loop form or parameter
  type moves global allocation's priority. The permuter has it: `olbabmsk`, `olcdc92h`, `olbtd0bp`.
- 1216, 932, 764, 668, 864: no hand trial; the records hold their search history (F157: 97k+23k permuter runs never went below 10;
  F342 and 668 are far, see `hard-m7-codegen6.md`). One stock-form permuter job per member below.

## Farm permuter jobs (`tools/permute_farm.py --time 30m --cores 8 --where any`)

All 23 jobs were submitted 2026-11-19 21:35-22:40. They queued on a full farm until about 00:15. At 01:05 no job had reached score 0. Finished (best permuter score): st19 `func_8010B64C` 685 (`okxychr7`), st05 `func_80123878` 1200 (`okxwhqnt`), st1a `func_80124158` 2275 (`okxorbyc`), st09 `func_801179AC` 2415 (`okxm643n`), st0e `func_8010D448` 3945 (`okxr14dp`), st1a `func_80125E80` 4005 (`okxtdn5x`). Partial at 01:05: st17 `func_80111780` 780, st19 `func_8010ABC0` 965, st1a `func_80128F2C` 1240, st14 `func_801059A8` 1260, st08/st05 720 stock 1375 each, st17 `func_801114E4` 1540, st19 `func_8010A924` 1865, st0e `func_8010C968` 5625; no gain yet on the st13 700, st03 424 (17-line form), st08 720 (new-order) and st14 700 jobs. Collect the running ones with `.venv/bin/python tools/permute_farm.py --collect JOB`. A permuter score is not a diff.py line count, and none of these is a match.

| Family | Member (start form) | Jobs |
|---|---|---|
| 1216 | st09 `func_801179AC`, st1a `func_80124158` (stock) | `okxm643n`, `okxorbyc` |
| 932 | st0e `func_8010D448`, st1a `func_80125E80` (stock) | `okxr14dp`, `okxtdn5x` |
| 424 | st05 `func_80123878`, st19 `func_8010B64C` (stock) | `okxwhqnt`, `okxychr7` |
| 424 | st03 `func_8011137C` (17-line form) | `ol1j89dj`, `ol22p83d` |
| 764 | st19 `func_8010ABC0`, st17 `func_80111780` (stock) | `oky0osfu`, `oky2yb5q` |
| 668 | st19 `func_8010A924`, st17 `func_801114E4` (stock) | `oky537uy`, `oky7njby` |
| 864 | st1a `func_80128F2C`, st14 `func_801059A8` (stock) | `okya1riv`, `okyc87z6` |
| 720 | st08 `func_8010A148` (stock), st05 `func_801214A0` (stock) | `okyek1sd`, `okyhtyzm` |
| 720 | st08 `func_8010A148` (new order) | `ol4wkrqc`, `ol5foeu3` |
| 700 | st0e `func_8010C968`, st14 `func_80104058` (stock) | `okyj8rhw`, `okymk3sl` |
| 700 | st13 `func_80108090` (18-line form) | `olbabmsk`, `olcdc92h`, `olbtd0bp` |

### Final permuter results (m7-lane6fix1 r1)

All 23 jobs ended at their 1,800 s limit (rc 124) and were collected into `build/us/permute/<func>/nonmatchings/` (gitignored) by
2026-11-20 01:50. Best permuter scores (mode: permuter): st13 `func_80108090` 30 (all three jobs); st03 `func_8011137C` 360 (both jobs);
st19 `func_8010B64C` 685; st17 `func_80111780` 780; st19 `func_8010ABC0` 965; st08 `func_8010A148` new order 985 (both), stock 1375;
st05 `func_80123878` 1200; st1a `func_80128F2C` 1240; st14 `func_801059A8` 1260; st05 `func_801214A0` 1365; st17 `func_801114E4` 1540;
st19 `func_8010A924` 1865; st1a `func_80124158` 2275; st09 `func_801179AC` 2415; st0e `func_8010D448` 3945; st1a `func_80125E80` 4005;
st0e `func_8010C968` 5625; st14 `func_80104058` 5625. None reached 0.

The three best outputs of the hand-seeded jobs, measured linked (the output's function put in the NON_MATCHING arm, `ninja`,
`tools/diff.py --unit U --nonmatching`, the file restored):

| Member | Output | Linked |
|---|---|---|
| st13 `func_80108090` | `func_80108090/output-30-1` | 4 differing lines / 38, 700:700; the gain comes from a dead test `if (row->f0A \|\| row)` (`row` is never null): a permuter device, not a form for C |
| st03 `func_8011137C` | `func_8011137C/output-360-1` | 14 / 418, 424:424 (not reviewed for form) |
| st08 `func_8010A148` | `func_8010A148-2/output-985-1` | 95 / 1025, 712:720 (not reviewed for form) |

Lever: st13's 4-line output says the s1/s2 order can move; a defined condition with the same effect on allocation priority is the next
hand trial. No match, no promotion.

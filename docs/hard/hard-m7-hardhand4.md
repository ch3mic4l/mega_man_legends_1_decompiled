# m7-hardhand4: hard hand pass 4 (st17 Stg_spawn_linked_records, st1d Stg_spawn_pass_nodes)

Task m7-hardhand4 r1 (Opus, 2026-12-14). Next two rows of the perm-hard1 permuter ledger (best score 266 each, no score-0 hit).
One reasoned hand attempt per function after reading the earlier logs. Every trial built the candidate body in the
normal translation unit (its `#ifdef NON_MATCHING` switched on), linked the overlay and scored it with `tools/diff.py FUNC --unit`
(linked). Nothing of either body is committed: neither function reached a MATCH, so both stay FUNCTIONAL.

MJS jobs: `261214-215232-6a60f8` (trials1: no `expected/` objects in the code snapshot, every row a harness error, rerun as
trials2), `261214-222021-a56f11` (trials2, 66 forms), `261214-224706-c67da5` (trials3, 11 forms).

## st17 `Stg_spawn_linked_records` (`src/ovl/st17/air_battle_timeline.c`, 1096 B)

Earlier logs: `hard-m7-fablepass2.md` (control-flow shapes for the clamp, switch, goto: 23 lines at best), `hard-m7-fablepass11.md`
(23 -> 17, experiment only), `hard-m7-astramax1.md` (F1 around the y store + the observed kind for `anim_id`: 6 lines, score 420;
the observed kind is not an admitted form).

Committed FUNCTIONAL body: 25 lines, 1092/1096 B (score 625). Two independent differences, as fablepass2 found:
1. The constant 1 of `f00`/`f04` sits in one long-lived register (`a3`) that cc1 reuses for `anim_id = 1` in the else
   arm about 80 instructions later; the target loads 1 again there (`li v0,1` in the delay slot of the clamp branch at +0x880).
2. The order of the `pos.x/y/z` stores and their reloads into `f1C/f20/f24` (the `lh v0,0x14` slot at +0x764).

What this pass tried (trials2, 66 forms: every F1 subset of the seven header stores, both reload orders, three `anim_id` forms;
trials3: duplicate arms combined with F1):

| Form | Lines / score / size |
|---|---|
| committed body | 25 / 625, 1092 B |
| F1 (`do { S; } while (0);`) around `pos.y = -0x400` | 19 / 390, 1092 B |
| F1 around y, reloads in x/y/z order | 16 / 375, 1092 B: difference 2 fixed; difference 1 left |
| + `anim_id = 1` stored in both arms of the clamp (D12 duplicate arms) | 8 / 430, 1096 B (size right) |
| + both arms also take `prev_anim_id` (and `f0C`) | 14 / 360 and 16 / 375, 1092 B |
| duplicate arms without F1 | 17 / 695 and 25 / 640 |
| F1 on any other header store, or on two of them | 17 to 41, all worse |
| permuter best (perm-hard1) rebuilt in place | 25 / 435, 1092 B |

What is left (closest form, 8 lines: F1 around y + x/y/z reloads + duplicate `anim_id` arms): the header still holds the
constant 1 in `a3` and the joined `sb` of `anim_id` reuses it (`sb a3,0xac`, delay slot `nop`), where the target loads 1 into `v1`
for the header and again into `v0` in the clamp's delay slot; and the `lh v0,0x14` reload sits one slot late (after `sh zero,0x18`).
The duplicate arms are cross-jumped back into one store, so the 1 stays one CSE value followed across the clamp's jumps. No
allowed lever left (control-flow shapes: fablepass2; the observed kind that breaks the CSE: astramax1, not admitted; D12 duplicate
arms: tried here). Stopped: stays FUNCTIONAL. A new lever would be one that ends the life of the header's 1 before the clamp.

## st1d `Stg_spawn_pass_nodes` (`src/ovl/st1d/text_801108AC.c`, 1248 B)

Earlier logs: `hard-m7-fnlstage5.md`, `-fnlstage8.md`, `-fnlstage9.md`, `-fnlstage11.md` (about 40 forms between them), `hard-m7-promo2.md`,
`hard-m7-nearretry3.md`, `hard-m7-opusform3.md` (the cause in reorg: `mark_target_live_regs` scans from the label after group 0's
f03 if/else and sees s3 live, because group 0's `i += 2` sets s3 with no REG_DEAD note; a separate group-1 counter gave 2 lines).

Committed FUNCTIONAL body: 5 lines (1 real), 1252/1248 B (score 175): group 1's `i = 1` (`li s3,1`) lands at the branch target
+0x1808 instead of the delay slot of the head compare at +0x17F4.

| Form | Lines / score / size |
|---|---|
| committed body | 5 / 175, 1252 B |
| group 1: `match` before `i = 1` | 4 / 265, 1248 B (`li s3,1` after the `move s7`) |
| group 1: `i = 1` in the for-init | 4 / 265, 1248 B |
| group 1: `off` first | 9 / 445 |
| both groups: index in the for-init | 14 / 720 |
| `match` s32 / s8; done flags u8 / s32 | 24 to 35, 10, 26 (worse) |
| perm-hard1 best rebuilt in place (`(i = list[1].key) == key`, not an allowed form) | 8 / 135, 1252 B |
| group 0 on its own counter `j` (declared before or after `i`) | 5 / 175, 1252 B (no change) |
| group 0's `j` in the for-init | 15 / 490 |
| + group 1's `i = 1` in the for-init too | 14 / 720 |

What is left: the same single slot as the committed body (`li s3,1` belongs in the delay slot of the head compare at
+0x17F4; we put it at the branch target +0x1808, 4 bytes longer). A separate counter for group 0 removes the missing REG_DEAD
note opusform3 named but changes nothing: reorg still does not steal `li s3,1` into the slot, so the cause is not (only) s3's
liveness after group 0. Every order of group 1's set-up (`i`, `match`, `off`) is worse. Stopped: stays FUNCTIONAL.

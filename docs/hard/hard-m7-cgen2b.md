# hard.md continued for m7-cgen2b r1

Lane 1 retried the eight `codegen` functions at `f5811ac9b435141ff2eafd558ba45ba129e8a13b`. All eight were FUNCTIONAL and passed
the brief's branch-change test. The 11-18 rulings allow marked F1 and F2 bodies and per-kind record casts at field access.
Figures below give differing lines, score and compiled size against the target. The scratch comparisons used the unit's
normal compiler settings and linked addresses. A promotion requires MATCH in the normal linked build.

| Function | Baseline lines / score (built / target bytes) | New measured forms | Disposition |
|---|---|---|---|
| st02 `func_80100F88` | 8 / 190 (332 / 332) | F1 around the `f24` clear: 2 / 60. The farm found a parked effect-state constant. Using a named field for the scene's linked-record address then gave 6 / 175 (328 / 332). Wrapping that named load in a second F1 boundary restored MATCH. | FAKEMATCH, 332 B, commit `2689e61dd`. Registered fixture `st02_Stg_scene_effect_step` retained. |
| st02 `func_80101CC0` | 42 / 890 (804 / 792) | Derive the final CD request mask from the earlier fade test: 28 / 810 (812 / 792). Sharing phase-advance stores: 33 / 940 (800 / 792). | FUNCTIONAL. The farm best overwrote the saved fade state. |
| st05 `func_8012B788` | 49 / 1485 (372 / 372) | F1 on the named position address: 50 / 1350 (372 / 372). F1 on the crossing product: 47 / 1470 (372 / 372). F1 on the band width and named position address: 49 / 1225 (384 / 372). Giving the next-entry test explicit returns with the F1 position address: 47 / 1235 (368 / 372). Isolating the band width and player load with F1: 46 / 1285 (388 / 372). | FUNCTIONAL. The earlier 46 / 1270 kept the target size. |
| st1a `func_80129EC4` | 60 / 3968 (500 / 536) | Split the scene tests and keep the mapped-table reads: 48 / 2033 (536 / 536). F1 on both scene reads and regrouped shade channels: 43 / 638 (536 / 536). Splitting the two shade shifts: 33 / 388 (536 / 536). F2 on the first scene's texture assignment: 31 / 173. Reorder the shade terms to reproduce both shifts: 29 / 163 (536 / 536). | FUNCTIONAL. The remaining frame is 0x28 against 0x20. |
| st19 `St19_fire_muzzle` | 81 / 2110 (548 / 540) | Typed kind bytes alone: 81 / 2110. Named working subrecord with two-element muzzle angle and shot-count arrays: 25 / 148 (540 / 540). Delaying the work pointer assignment: 21 / 463 (540 / 540). Limit F2 to the player-coordinate copy and piece aim: linked MATCH. | FUNCTIONAL. The shared-header conflict required reverting the promotion. |
| st05 `func_801214A0`, st06 `func_8011CBE4`, st08 `func_8010A148` | 59 / 2175 (716 / 720) each | In st05, hold the signed Z coordinate and use the record's named flag byte. Positive-first absolute values with F1 on the X assignment give 41 / 1060 (720 / 720). Hold the signed braking gap and the two route bytes separately, and put an F1 boundary around the ramp clear: 35 / 295 (716 / 720). Restoring the checked-in `StgSubCC` flag access gives 39 / 210 (720 / 720). Narrowing the gap in the two braking tests gives 33 / 470 (716 / 720). Splitting the braking-distance assignment gives 22 / 115 (720 / 720). | All three FUNCTIONAL. The remaining differences are register choices and address displays. |

The initializer's farm run `nk4gxcm8` used the 2-line seed on eight cores with NFS. It found score zero at iteration 1,073 and exited 0 after 32 s.
The preceding retry reported 6 lines at score 190 with its display settings. The committed body uses the named `f24`
scene field and both one-statement loops from the linked verification.

The phase-handler farm run `nk8479ya` used the 28-line seed on eight cores with NFS and reached score 260 from a farm score of
725 over 170,135 iterations. It ended at the 1,500 s time limit (rc 124). The best candidate overwrote the saved fade state with
1 for a preceding store, so it passed the mask to the enqueue call even with fade disabled. The earlier unprototyped
two-argument call leaves a residual register in a three-argument ABI. The routine-1 consumer ignores that request word, but
the enqueue routine stores it. The new seed supplies a defined third argument on both fade paths.

For the sprite, the older 12-line measurement used signed byte offsets as indices into extern C objects. The fixture exercises
the full signed byte range. The new variants use the mapped PS1 addresses and keep the scene halfword within `D_800C4C48`.
The halfword access through the separate one-byte `D_800C4C50` symbol remains ruled out.
Farm run `nl5vo1fu` used the 33-line seed on eight cores with NFS. It reached score 30 from 240 over 45,564 iterations
and ended at the 1,500 s limit (rc 124). Its usable F2 candidate tests the initialized UV selector and duplicates the texture
assignment under scene 0x1B00. Reordering the shade shifts leaves only the frame and relocation-display lines in the scratch comparison.
The compiler still reports 8 local frame bytes with separate multiply scopes and explicit halfword conversions.

The muzzle farm run `nl4wxkv4` used the typed 25-line seed on eight cores with NFS. It reached score zero from a farm score
of 120 at iteration 1,081 and exited 0 after 11 s. The earlier 25 / 148 body reached the same figure using raw shot-work
offsets. The farm's best candidate duplicated the entire piece block under an always-true
member-address test (D11). Testing the actual muzzle side and duplicating only the last three stores and call under F2
gave a 540 B linked MATCH and a green `make check`.

The angle and count arrays model the two indexed halfword sequences in `func_80105E30`. The count guard limits the selector
to 0 or 1. The piece allocator uses a separate pool, and `func_8001A050` reads the position without mutating the actor.
The st19 +0x58 dispatch table entry for kind 0x41 reaches `func_80105474`, and the 0x3C0-byte slot contains the work at
+0x2E8 accessed by its init, update and firing routines. Promotion commit `79395128e` kept the registered fixture.
`branchclash.py` found conflicts in `include/ovl/stgrec.h` with `master` and `lane6`. Revert `849e43460` restored the
original body and shared header. The branch-clash check passed after the revert.

For the route-speed family, farm run `nm3me4g2` used the score-210 st05 seed on eight cores with NFS. It improved from a farm
score of 175 to 80. The last recorded iteration was 42,774, and the run ended at the 1,500 s limit (rc 124). The best form
assigns `f44 - 0x140` to the braking-distance local before using that value as a subtrahend in the same branch. The normal
compiler reproduces the original 720 B size and leaves 22 differing lines. The remaining register choices include the ramp
limit, the `StgSubCC` pointer, the signed gap and the first braking product. Splitting the route lookup and moving the ramp
initialization earlier retained the same score. No st05 match was available to carry across the family.

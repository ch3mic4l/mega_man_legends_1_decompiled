# m7-promo3 r1: FUNCTIONAL -> MATCHING promotions, m7-promo2's branch-changed census rows (lane4)

BASE `c4eeece0f5` (the Step 0 master merge). Pool (the brief): m7-promo2 r1's 67 `branch-changed` rows (30,036 B), re-tested per file at
BASE. A file counts as changed by branch `<b>` only if `git diff master <b> -- FILE` is non-empty and `git log --no-merges master..<b> -- FILE`
lists a commit, for decomp, lane3, lane6 and swfix (the brief's list; lane4 is this branch). The file is the one holding the function's
`INCLUDE_ASM` line. 51 rows (24,008 B) are still branch-changed (listed in `docs/hard/hard-m7-framesib4.md`, "m7-promo3 r1"); 16 rows (6,028 B)
are freed, two of them (st02) changed only by farmhits (lane1's branch, not in the brief's list). Every freed row is still FUNCTIONAL at BASE.

Figures: `tools/functriage.py --only ... --measure -j 8 --inplace` at BASE after `make expected` (scratch `tools/diff.py --nonmatching`, then the
body measured in the linked build). In-place figures below are `tools/diff.py` lines with the body moved out of its `#ifdef NON_MATCHING`.

## Rows

Measured tries (a form written and measured) first, then triage (read, not edited).

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st06 `Stg_linked_slot_create` (276 B) | FUNCTIONAL | in place MATCH (narrow `s16`/`u8` local copies, refused) -> `(s16)slot_index` casts with `STG_SET_HALF_PAIR_WORD(f328, f32A, ...)` for the two +0x328 words: 16 lines (264 B) | The asm keeps the incoming index in s1 and an unextended copy in s3 (`addu s3, s1, zero` before the call; `sll/sra` from s1, `index - 3` from s3): two variables, which only the narrow copy gives. The callers pass words (`j`, `hold`), so an `s16`/`u8` parameter is the refused narrow-param form (R3). Not committed. |
| st06 `St06_step_damage_and_death_fx` (760 B) | FUNCTIONAL | in place 4 lines (one real: 3 are branch targets of the 4-byte size change), was 6 (ovlretry1) | The one real line: the asm sign-extends `rnd` (`sll 16; sra 22`) before `(rnd >> 6) & 0xF`; cc1 folds it to `srl 6`. `off[2] += ...`, `(s16)(rnd >> 6)`, `(s32)rnd >> 6`: 4 lines each; `(rnd & 0x3C0) >> 6` 5; `rnd / 64 & 0xF` 7 (772 B); `s32 rnd` with `(s16)rnd >> 6` 65 lines (740 B: the s0/s3 pair comes from the `s16` local). Farm permuter `w26po8pc` (8 cores, 1,500 s, 61,212 iterations) on the in-place body: best score 10, no hit (ovlretry2's `smxx40bu` also stopped at 10). |
| st11 `Stg_launch_from_third_point` (260 B) | FUNCTIONAL | in place 6 lines with the hand `*(u32 *)` clears at +0x08/+0x0C (D16) -> `STG_SET_BYTE_QUAD(f08, f09, state, f0B, 0...)` and `STG_SET_BYTE_QUAD(f0C, f0D, f0E, f0F, 0...)`: 6 lines (score 30) | The D16 casts go, the figure stays: after `addu a0, s0, zero` (the `func_8002FEA4` argument) the asm stores f1C/f24/f20 through s0, cc1 through a0 (six base-register lines). ovlretry1's F1 variants 9-16 lines; farm `smv71tyo` none. Not committed. |
| st02 `Stg_init_sequence_actor_cd` (132 B) | FUNCTIONAL | in place MATCH, not edited | The MATCH needs the third argument through a cast function type (`RegisterFn3`; main's `func_8002F9C4` takes two): incompatible-call / unprototyped-args, refused (R3, never FAKEMATCH). The plain call is 4 lines short (retry25d). The `St02Bytes140` view is pad-prefixed too. |
| st06 `Stg_route_check_entry` (456 B) | FUNCTIONAL | in place 5 lines (score 75), not edited | The `sub->dir` reload in v1 vs a0 and one `addiu` order; regperm2 and farm `c55ixm51` (best 60). |
| st1a `Stg_colour_fade_step`, `Stg_colour_fade_step_alt` (436 B each) | FUNCTIONAL | 8 lines, not edited | Needs `func_800318D8` declared non-`void`; m7-calleetype1 shows it is really `void` (no reads in 209 calls): a refused device. |
| st02 `Stg_scene_phase_step` (360 B) | FUNCTIONAL | in place 10 lines, not edited | One-use pointer to `D_800BBA98` (D7) and a hand `u16` store over f1C's high half (+0x1E); farm `smvrwqa3` best 335. |
| st1a `St1a_init_carrier_attachment` (480 B) | FUNCTIONAL | in place 12 lines (scratch 6), not edited | Hand word clears at +0xBC/+0xC8, `StgPos` copies through views (+0xCC, the carrier point), an `(s16)` store over the +0xAC byte pair, the whole-record `StgMove` view; farm `smx7o5s2` none. |
| main `Model_draw_jointed_pools_unflagged` (144 B) | FUNCTIONAL | in place 12 lines, not edited | The original builds both end addresses as numeric `lui/ori` pairs (cc1 folds to `lui/addiu`); a game record through `memmap.h` is refused (11-04). permsweep1 best 190. |
| st0c `Stg_launch_from_third_point` (260 B) | FUNCTIONAL | 7 lines by name (the in-place build fails), not edited | The st11 body; the same register choice. |
| st0c `Stg_track_player_pitch` (456 B) | FUNCTIONAL | in place 17 lines (D7), not edited | Farm `smwo8ssf` best 60. |
| st1a `St1a_step_spinning_fade` (300 B) | FUNCTIONAL | in place 22 lines, not edited | Farm `smv7bd2s` best 1200. |
| st0c, st12 `Stg_route_turn_advance` (424 B each) | FUNCTIONAL | in place 24 lines each (the in-place build fails), not edited | Farm `smx55tdi`, `smwfflhz` best 580. |
| st19 `Stg_route_turn_advance` (424 B) | FUNCTIONAL | in place 25 lines, not edited | Farm `smwgrqsu` best 575. |

st1b `Stg_route_turn_advance` was measured (24 lines) in the first census pass, whose file lookup took a prototype's file; with the
`INCLUDE_ASM` file (`src/ovl/st1b/route_actor.c`) it is `branch-changed` (lane6) and is excluded (not edited).

## Item 3 (lane4's names)

- st06 `func_80108170` -> `Stg_run_row_handler_e` applied (`3797fddf68`): the rename m7-promo2 r1 reverted (lane6 m7-stgapply64 r1, since
  merged). `git merge-tree` of the probe with every open branch: clean in game code (lane6: `config/symbols.us.ovl.st06.txt` and st00's only,
  not counted); `tools/branchclash.py` after the commit: OK.
- st0c `func_80101968` -> `Stg_run_row_handler`: skipped. The probe conflicts with lane3 in `src/ovl/st0c/subgate_scene_and_near_actors.c` and `include/ovl/st0c_decls.h`.
- main `func_800318D8` -> `Pool_defer_class60_free`: skipped. `tools/rename.py` probe (141 files): conflicts with lane6 in `src/ovl/st05/stage_objects.c`.
- main `func_80032488` -> `Actor_anim_step_primary_b` (m7-promo1's proposal): skipped. The probe (166 files) conflicts with farmhits (st05 x10 and
  more), lane3 (st06 x3, st16, st19 x2), lane6 (st07, st1b x2, st1e x2) and swfix (st13 `text.c`, st1a `actor_chaser.c`).

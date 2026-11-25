# m7-swpromo1 r1 hard log (swfix, 2026-11-25)

BASE: `7afc64379d603e580127d38512848173052b7060` (`git merge --no-edit master`).
Census: `tools/functriage.py --measure -j 8` at BASE. Pool: (a) the 17 rows m7-neonpromo1 r1 skipped as `branch-changed`, re-tested
here; (b) overlay FUNCTIONAL rows over 60 lines in `st10`-`st1f`, smallest first. Figures are `tools/diff.py FUNC --nonmatching`
(differing lines) unless the row says "linked" (`tools/diff.py FUNC` with the function as plain C).

## Promoted (4 functions, 2,276 B: 3 MATCHING, 1,444 B; 1 FAKEMATCH, 832 B)

| Function | Unit | Bytes | Before -> After | Tier | Commit(s) | Notes |
|---|---|---:|---|---|---|---|
| `Stg_route_update_speed` | st05 | 720 | 7 -> 0 (MATCH) | MATCHING | `c6c416f70b`, `9384cd5e17` | neonpromo1's st06/st08 form: `abs()`, per-kind `St05RouteRec`/`St05RouteCC` (form 2) |
| `Stg_route_turn_advance` | st05 | 424 | 8 -> 0 (MATCH) | MATCHING | `43f25a410b`, `9384cd5e17` | same family form; `turn_rem > turn_half` |
| `St0e_step_hit_swing_decay` | st0e | 300 | 34 -> 0 (MATCH) | MATCHING | `cb1aaea919`, `7e18857362` | per-kind `St0eSwingRec`/`St0eSwingCC` (form 2) for the +0xF4 halfword and the +0xFA toggle byte, `abs()` |
| `Stg_homing_trail_step` | st1a | 832 | 91 -> 0 (linked MATCH) | FAKEMATCH(ps1-split) | `3d7c09b43f`, `6cdd30e8a5`, `3edc05f446` | lane6 ovlpromo1's 17-line form; the steering arm moves the shot itself (cc1 merges the two moves), `speed` reused for the clamp, per-kind `St1aHomingRec` (form 2; first committed pad-prefixed, rebuilt from StgRec's regions in `3edc05f446`); `PS1_RESIDUE` on the two SVECTOR pads (R2): the functest's partial-vector checks need the zero pads on PC |

## Examined, kept FUNCTIONAL

| Function | Unit | Bytes | Before -> After | Notes |
|---|---|---:|---|---|
| `St05_test_gate_crossed` | st05 | 372 | 49 -> 38, not applied | `XTail` nested-type form. Farm permuter `wgbmsxgm` (25 min) on the 38-line form: best score 195, no hit; its best form re-derives `(&e->t)->` per access. The rest needs nested `Ent6` struct work |
| `Stg_step_scaled_motion` | st1a | 704 | 52 -> 11 (linked), not applied | `St1aScaledRec`/`St1aMatrixDraw` per-kind view (form 2), `draw` assigned just before the `f6E` increment, the position stores chained (`saved.x = pos.x = fix.x >> 16`), `D_80133100[4]` indexed by `f03`. Needs a `s32 unused[4]` frame pad (a frame sibling, refused form). The rest is the clamp's register choice (the target loads the limit into `lower`'s or `upper`'s register and copies it); 14 clamp shapes measured, none under 11 |
| `Stg_init_scaled_motion` | st1a | 684 | 45 -> 38, not applied | the same draw view: the `draw` pointer folds into `record + 0x8C` wherever it is set (top, arm, before the calls); the else arm's multiply order differs |
| `Map_ground_height` | main | 572 | 58 -> 24, not applied | direct copy `*(StgPos *)scratch = *(StgPos *)pos` (a hand cast; would need a split macro), part/type loaded after the box stores, entry assigned from the chain. The rest is a register permutation (entry/cnt/part in s1/s2/s3) and the prologue order; mainretry7's permuter best was 760 |
| `Stg_step_sprite_sequences` | st00 | 312 | 35 -> 35 | a cursor-local try gave 37 (worse) |
| `Stg_step_sprite_sequences_alt` | st00 | 312 | 35 -> 35 | twin of the above, same result |
| `Stg_step_sequences_ab` | st00 | 360 | 40 -> 40 | same shape; no gain |
| `Moji_build_window_prims` | main | 556 | 51 -> 51 | a typed-prim try gave 113 (worse) |
| `St06_step_intro` | st06 | 728 | 47 -> 18 (score 305), not applied | case 1's `kind`/`f09` and case 3's `f00` as direct `((PL_WORK *)D_800B51B0)->` accesses; `player->` elsewhere. Only case 6 differs: the target keeps `&player->f09` in s0 and reaches `f00` / `f76` as -9 / +0x6D from it (gcc related-value CSE); a block-local `pl`, `+= 1` and a `u8 *` gave 20-25. Farm permuter `whx6gl8u` (25 min) on the 18-line form: no hit, best score 260 through a `new_var` copy of `player` (a device) |
| `St17_draw_sphere_quads` | st17 | 496 | 62 -> 40, not applied | a zero local OR'd into `packet[3]` / `packet[5]` (the target holds a zero in s7) gives 40-44 by where it is set; that is a parked constant (refused device, 2026-11-01). The rest: the f0F colour before the f0D radius, `c << 16` kept apart from 0x2E000000, the packet store order, the table pointer spilled to sp+0x18 |
| `Stg_ring_rows_emit_fade` | st17 | 764 | 86 -> 36, not applied | lane6 ovlpromo1's form (35 there) with `packet[4]` after `packet[2]` and `B \| 0x2e000000 \| G \| R`: 36 here. The rest is register choice (target: index s1, packet s2 at once, angle s0; ours index s0, angle t0, delta s1); `u16`/`s32` angle, angle hoisted or sunk, `s32 i`, late `packet` measured: 36-112 |
| `Stg_ring_rows_emit_expand` | st17 | 668 | 94 -> 89, not applied | lane6's notes applied: the fade store order (1, 2, 4, 7, 9, 3, 5, 6, 8), the `+0x98` halfword as one access, the raw `rise` read first. A `s32 unused[4]` frame pad gives 70 (a frame sibling, refused). The rest is register choice through the whole body (r in s3 and packet in s2 in the target) |
| `Stg_ring_rows_emit_expand` | st19 | 668 | 94, not measured again | same asm as st17 |
| `Stg_draw_radial_bands` | st1a | 680 | 114 -> 14, not applied | fade's shape: a view of the +0x440 area (slot-array address at +0x60, `s8` ages at +0x72) and of the 0x10C-byte slot (`pos` at 0x14), `s16 angle`, an `s16 age` read before the test and then reused for the elapsed value (`age = delta`, `packet[6] = age + 8`), the colour as three locals (`B \| 0x2E000000 \| G \| R`), `packet[4]` after `packet[2]`, the trig offsets in an `offset` temp (the functest needs the slot reads after each call and the u32 product). That form passes `st1a_Stg_draw_radial_bands` (209,409 checks). Left: the second age read (the target loads it with `lbu` and sign-extends it, 8 B) and one scheduling swap; `s8`/`u8` ages, a separate `s8` local and a raw `height` first did not help. Not applied: the area view is pad-prefixed and would need a kind type built from StgRec's regions up to 0x4B4. Farm permuter `wig1h5px` (25 min) on the 14-line form (score 875): no hit, best score 305, which keeps the elapsed value in the `s16` radius local (narrows it: not equivalent) plus a `new_var` device |
| `St19_sparks_step_draw` | st19 | 436 | 72, not attempted | lane6's note: the target keeps a zero in s7 ORed into the colour word, which only a parked constant reproduces (refused device) |
| `Stg_ring_rows_emit_fade` | st19 | 764 | 106, not measured again | same asm as st17 (lane6: the st17 form with `D_801180A4` gives the same figure) |

## Excluded

| Function | Unit | Bytes | Exclusion | Notes |
|---|---|---:|---|---|
| `Stg_interactive_object_state` | st09 | 1,080 | brief skip (family) | ruled back to FUNCTIONAL (cancelling-arithmetic device); the st1d/st00 rows are named in the brief, st09/st1a are the same body |
| `Stg_interactive_object_state` | st1a | 1,080 | brief skip (family) | as above; also `branch-changed` (lane3) |
| `Map_trigger_lookup` | main | 1,140 | over 1,000 B | FUNCTIONAL-first; newest figure 45 (not under 10), no attempt |
| `Moji_cmd_CE_name_entry` | main | 1,316 | over 1,000 B | FUNCTIONAL-first; newest figure 48, no attempt |
| `Map_edge_move` | main | 1,136 | over 1,000 B | FUNCTIONAL-first; newest figure 57, no attempt |
| `Stg_fx_spark_line`, `Stg_fx_sparks_update`, `Stg_watch_update`, `Stg_spawn_pass` | st14 | | branch-changed | lane6 (m7-ovlpromo2fix) changes `st14/text_801011D4.c` |
| `Stg_fx_spark_line`, `Stg_fx_sparks_update` | st1a | | branch-changed | lane3 / lane6 |
| `Stg_watch_update`, `Stg_spawn_pass` | st13 | | branch-changed | lane3 (m7-stgunblock5) |
| `Stg_watch_update` | st1a, st1d | 1,216 | over 1,000 B | FUNCTIONAL-first |
| `Stg_scroll_sprite_list` | st1e | | no attempt | lane6 refused it (a `list[-1]` underrun in the only matching form) |

Not reached in the time box: `St19_step_aim_release_child` (140), `Stg_spawn_pass` st1d (184, a family whose other copies are
branch-changed). `St1d_step_damage_dispatch` (1,304 B) is over 1,000 B (FUNCTIONAL-first).

Hint (not this pool): `Stg_route_turn_advance` in st12, st19 and st1b is still FUNCTIONAL (24/25 lines at BASE); the st05/st06/st08
family form may match them as it stands.

Permuter jobs: both ran on forms whose differing-line count (18, 14) is above the brief's 1-4-line guideline; in each the real gap was
one feature (a base register, one load form), which is why they ran. Neither applied.

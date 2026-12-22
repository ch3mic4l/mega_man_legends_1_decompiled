# m7-remh0 r1: H0 and remstudy stage retries

2026-11-11, farmhits; BASE `cf20145ad7359f3f4ef4e9e8eeebf8013a3ca03b`.
No master merge. The remb5f comment review fix was committed first.
Three promotions (1,904 bytes); five unchanged FUNCTIONAL rows; four H0 skips.
Farm test: lane tip, orchestrator. No farm TEST or permuter was submitted.

## H0 prerequisite

The real byte fields +70..77 and their named field macros were implemented in
`a29b459fc` after a clean header branch check. Normal linked comparisons of all
37 affected MATCHING functions remained MATCH, `make check` was byte-identical,
`make pc-check` passed, and all 160 individual fixtures of touched units passed.
Formlint (37 functions), devicelint, extentlint, xdeclcheck and tablecheck passed.
No neighbour byte change was observed. The post-commit branch check then found
`branchclash: CONFLICT src/ovl/st13/objects_and_actors.c with lane4` (func_8010EFD4).
The entire H0 commit was reverted in `aa8f69434`; the follow-up branch check
passed. Shared-header and migration edits therefore have no net effect here.
The four dependent rows remain unchanged, rather than relying on scratch matches
from a prerequisite that could not be retained.

## Assigned rows

Every row had a clean pre-edit branch check. Each retained promotion and naming
commit also passed branchclash. No multi-call R2 scope was used.

| ID | Unit / original function | Ruling and exact condition | Result |
|---|---|---|---|
| 113 | st08/near_actors / func_801055A4 | WIDESTORE: real +70..77 bytes required before aligned adjacent same-base field macros | H0 conflict skip; original FUNCTIONAL and fixture retained. The H0-dependent scratch was 372/372 B with zero score; this is not a landed promotion. |
| 115 | st08/near_actors / Stg_init_inward_slide | WIDESTORE: H0 plus an honest multi-field StgInward348 | H0 conflict skip. An all-member view trial was 468/468 B, one differing jump line (score 5); no normal linked promotion attempted after H0 reverted. |
| 32 | st03/forest_dialog_partner / func_8010B6D0 | WIDESTORE: real +74..77 bytes and actual halfword/rotation fields | H0 conflict skip; original retained. H0-dependent scratch 268/268 B, zero score, is not promotion evidence. |
| 118 | st08/walkers_and_painter / Stg_init_animated_object | WIDESTORE: H0 real +70/+74 word extents | H0 conflict skip; original retained. H0-dependent scratch 320/320 B, zero score, is not promotion evidence. |
| 114 | st08/near_actors / func_80105F1C | R1: typed +348 hit sub-area formed once at the top; no call to the else-arm use; real hits member | Partial R1 trial misses: 416/420 B, 7 differing lines, score 330 (baseline 3 lines, 305). Copy/scheduling blockers remain; original retained. |
| 137 | st09/ground_objects / func_80111218 | D7: honest typed record with two or more distinct fields, also across calls | Promoted 568 B normal linked MATCH; StgTabRec fits f4E0[0x14] and uses f00 flags, f04 countdown, f08 reset. Named Stg_turn_to_box_midpoint; fixture removed. |
| 105 | st06/flyers_and_routes / func_8011C890 | Plain legal code, no alias/register-shaping local | Baseline remains 456/456 B, 6 lines, score 80. Prior remb1f farm run c55ixm51/j1053 reached 60 without zero; not repeated without a new legal hypothesis. Original retained. |
| 196 | st0d/boat_shop_scenes / func_8010390C | Q31: two real adjacent aligned bytes on one side-effect-free base, one u16 read | Promoted 900 B normal linked MATCH; f08/f09 read through the macro, f09/f10 and init->f02 through declarations. Named Stg_step_scene_animation; fixture removed. |
| 19 | st02/opening_flight_scene / func_80100524 | Plain global update; no early saved address device | Direct D_800BBA98 trial misses: 360/360 B, 27 lines, score 795 (baseline 10 lines, 650). Original retained. |
| 21 | st02/opening_flight_scene / func_80100F88 | Plain global/flag clears; no parked mask/address device | Direct D_800BBC02 and f00 trial misses: 332/332 B, 36 lines, score 1925 (baseline 8 lines, 190). Original retained. |
| 226 | st0f/area_spawns_and_near_actors / func_80103A74 | R1: typed actual sub-record pointer set once at the top, held in its own register, no call between set and use; early addiu cited | Promoted 436 B normal linked MATCH; named Stg_step_player_turn_sequence, fixture removed. D7 lint counts calls in preceding switch arms, but no call lies on the only path reaching sub->flags (80103AA0 to 80103B98); the other arms break. The comment states this R1 proof. |
| 213 | st0e/ruins_actors / func_801081AC | Partial R1 at +CC does not approve undeclared +F4/+FA layout | Removing raw sub pointer misses: 272/300 B, 37 lines, score 1420 (baseline 276/300 B, 34 lines, 1295). No honest declared view spans the uses; original retained. |

## Measurement limits and rejected forms

Scratch figures above come from the actual unit compiler and compare relocated
objects by name; they are diagnostics, not address-resolved promotion proof.
Only the retained promotions use the normal linked build and byte-identical
whole-image check. A first Q31 trial put PS1_P inside the macro base and was
rejected by devicelint. A whole-function scene pointer then changed bytes and
was rejected. The retained pointer is scoped beside the read after the calls,
so the macro base is side-effect free and no address is parked across a call.

The remaining new-form misses did not improve toward zero under the allowed form, so
no automatic permuter run was justified. ID105's prior bounded search was not
repeated. No fake view, multi-call R2, frame device, carry device or ABI change
was introduced. ID213 needs an honest per-kind layout for +F4/+FA before a
full retry; R1 alone does not answer that layout question.

The remb5f review addendum replaced the duplicate comments on
Stg_turn_relative_to_player, st05 func_80111CEC and st08 func_8010683C with one
short behaviour summary each, in its own first [sym] commit.

The current name of st05 `func_80111CEC` is `St05_init_near_object_with_companion`.

## remh0 review fix (m7-remh0b r1)

The scene animation reads Scene_work through its real SceneRec type: f08/f09
are the adjacent aligned Q31 bytes, and f10 is the scene counter word.
The earlier StgRec view was an actor type at the same offsets and did not
satisfy Q31. The scoped pair-read base is now SceneRec *; obsolete PS1-layout
tags on these declared field reads are removed. scene.h was already included.

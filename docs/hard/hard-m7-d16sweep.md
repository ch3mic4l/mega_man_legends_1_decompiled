# D16 sweep: sites with no ruled form yet

The D16 sweep tasks (m7-d16sweep5, 6, 7) replace hand-written cast stores over typed fields with the ruled macros
(`include/ovl/stgrec.h`, `include/ps1ops.h`; user 2026-11-08 and 2026-11-10). This log lists the sites the sweep carries:
a ruled macro exists for the class, but it changes the PS1 bytes, or `--classify` gives no allowed form. They keep the cast
store until a ruling or a typed record gives them a form.

## st14 `func_8010E594` (`src/ovl/st14/boss_and_lake_group.c`), carried (orchestrator 2026-11-23 21:41, m7-d16sweep6 review)

The function resets a sub-record: four halfwords to 0, two halfwords to -1, two words from tables. m7-d16sweep6 converted the
four zero halfwords to `STG_SET_BYTE_PAIR` (reviewed). The other three sites date from before m7-d16sweep6 (its BASE `bc334b2f20`)
and are carried. At m7-d16sweep7's BASE (`7de1eb5e63`), the body is exactly `bc334b2f20`'s apart from the four reviewed
conversions: `git diff bc334b2f20 7de1eb5e63 -- src/ovl/st14/boss_and_lake_group.c` shows only those four lines.

| line | store | class | form tried | result |
|---|---|---|---|---|
| 1023 | `*(s16 *)((u8 *)r + 0x08) = -1` over `f08`, `f09` | A2 | `STG_SET_BYTE_PAIR(r->f08, r->f09, 0xff, 0xff)` | with line 1024 too: `tools/diff.py func_8010E594` 1 differing line (score 5): `li v0,-1` becomes `li v0,0xffff`. The macro's u16 value is built with `ori`; the original loads the constant -1 with `addiu` and stores the halfword twice. ST14.BIN differs (`make check` failed in m7-d16sweep6; re-measured 2026-11-23 in m7-d16sweep7) |
| 1024 | `*(s16 *)((u8 *)r + 0x02) = -1` over `f02`, `f03` | A1 | `STG_SET_BYTE_PAIR(r->f02, r->f03, 0xff, 0xff)` | same line (both stores share the `v0` constant) |
| 1025 | `*(u32 *)((u8 *)r + 0x0C) = D_80115D54[table_index]` over `f0C`..`f0F` | C-wide-computed | none: `--classify` says "by hand: a computed value over three or four fields (no allowed form)" | not tried |

No ruled form yet. Possible levers (each one needs a ruling): a pair macro whose PS1 arm takes the signed constant
(`(s16)-1`), or the post-1.0 per-kind record types (`docs/PLAN.md`, M12 note), which would give this sub-record halfword fields.
These sites are not retried by the sweep (orchestrator 2026-11-23 21:37).

## Other sites the sweep leaves

At m7-d16sweep7's BASE, `devicelint --classify --summary` counts 44 sites. Those with no allowed form (`--classify` macro column
"by hand", 29 sites, and class B, 3 sites with no macro) are listed in `.venv/bin/python tools/devicelint.py --classify --tsv`.
Per file (m7-d16sweep7 r1 review, P3): st00 `text_801010C4.c` 3 A1, st02 `text_80103D8C.c` 3 E, st06 `flyers_and_routes.c` 2 C-wide
and 2 C-wide-computed, st14 `boss_and_lake_group.c` 1 A1, 1 A2 and 1 C-wide-computed, st10 `text.c` 1 A1 (the hopper clear), 1 C-wide (a `-= 1`
compound store) and 1 C-wide-computed (`func_80100C10`), st0c `text.c` 1 A1 (the hopper clear), and the B sites of st00 `text_80111718.c`,
st11 `text.c` and st14 `interactive_and_patrol_actors.c` (1 each): 20 sites in those rows, the other 24 in the remaining files (st00 `text_80111718.c`'s second site among them). The 29 "by hand" sites include the two st06
computed stores, st10's two and st14's computed store.
The two hopper clears (st10 `Stg_hopper_bounce_drop`, st0c `func_80102568`) have a macro but no observation point for a
functest (m7-d16sweep6 report): f0B is rewritten before any call or read.

## m7-sceneuse1 r3 (the d16sweep8 item)

Five of the sites above went to the ruled macros once their claims were no longer live (ruling 23: stgapply33 and stgapply34
done, no queued or running task's row names the files): st02 `text_80103D8C.c` `func_80104AB8`, 3 E (`STG_SET_HALF_PAIR_WORD`
over `f38.x/y` and `f38.z/w`, the word reads kept as they are, 11-10 rule), and st06 `flyers_and_routes.c` `func_80119514` and
`func_801196E8`, 2 C-wide (`STG_SET_BYTE_QUAD` over `f08`/`f09`/`state`/`f0B`). `make check` byte-identical; new functests
`st02_StgFx_step_particle_emitter` (the same 133-instruction asm as st00 `func_80117D80`, whose test it mirrors) and `st06_func_80119514`
(both functions); a hand mutant storing only part of the field failed at each of the five sites. `devicelint --classify
--summary`: 44 sites to 39 (24 functions, 18 files). Left: st06's two computed words at +0xC (C-wide-computed over four fields,
no allowed form) and st00 `text_801010C4.c`'s three A1 sites, which lane6's m7-stgapply37 r1 brief takes (its item 1, the
stgapply16 D16 patch).

## m7-sceneuse1 r4 (the D16 sweep from 39)

`devicelint --classify --summary` at r4's BASE (`0725468703`): 39 sites in 24 functions, 18 files (as r3 left it). No site was
converted, because none is both ruled and free:
- st00 `text_801010C4.c` (3 A1, `func_80102884`, `func_80102AE0`): left to lane6's running m7-stgapply37 r1, whose brief item 1
  applies stgapply16's saved D16 patch to exactly these sites before the five-copy renames.
- st10 `text.c` `Stg_hopper_bounce_drop` and st0c `text.c` `func_80102568` (1 A1 each): the hopper clears, no observation point
  for a functest (m7-d16sweep6, above).
- st14 `boss_and_lake_group.c` `func_8010E594` (A1, A2): carried, not retried (orchestrator 2026-11-23 21:37, above).
- The other 32 sites: `--classify` gives "by hand" (C-prim 8, C-wide 4, C-wide-computed 9, E 8) or class B with no macro (3).

## m7-sceneuse1 r5 addendum (2026-11-24): the two st06 C-wide-computed stores

The sceneuse1 r3 review's two P2 sites (st06 `flyers_and_routes.c` `func_80119514` and `func_801196E8`, the table word `e->f4` stored
over the byte fields f0C..f0F) now go through the ps1-split macro `PS1_SET_BYTE_QUAD_WORD` (wide-store, user 2026-11-19 R1; as st1a
`MainGate_start_cursor_script`), so both functions are FAKEMATCH(ps1-split, edited body) with the functests kept (`src/pc/functest/st06_func_80119514.c`,
split into the registry rows `st06_func_80119514` and `st06_func_801196E8`: fakematch needs a row per FAKEMATCH function). In the same bodies the `+0x328` words became `STG_SET_HALF_PAIR` / `STG_SET_HALF_PAIR_WORD` over `f328`/`f32A`, the
`StgStateHw` view clears `STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0)`, the `*(u8 *)&o->f0C` cast the field itself and the `StgMove` view
`o->pos`. Measured: `tools/diff.py` MATCH for both, `make check` byte-identical; the functest gained partial-store controls for the
byte and halfword +0xC and the halfword +0x328 (299 + 157 checks), and four hand mutants (byte-only and halfword-only +0xC, halfword-only
+0x328 in each function) each fail it. The C-wide-computed count above drops by 2 (9 -> 7 by hand).

## m7-d16sweep8 r1 (the D16 sweep from 34)

`devicelint --classify --summary` at the pass's BASE (`6f6bd99bf5`): 34 sites in 20 functions, 16 files (the lanes' stgapply rounds
took the st00 `text_801010C4.c`, st02 and st06 `flyers_and_routes.c` sites). The classifier names a macro only for the two hopper clears and
the carried st14 pair (above), so the pass looked again at its "by hand" rows.

**Converted in r1, reverted by m7-d16sweep8fix r1 (below): the 8 E sites, compound halfword stores over two byte fields.** `--classify` says "by hand: a compound store reads the word
(no allowed form)", a reason written before question 31 of 2026-11-10 ruled the read macro `PS1_GET_BYTE_PAIR_HALF` (stage name
`STG_GET_BYTE_PAIR_HALF`). Read and store are both ruled, so the plain form is `STG_SET_BYTE_PAIR_HALF(lo, hi,
STG_GET_BYTE_PAIR_HALF(lo, hi) + K)`, the form st08 `Stg_step_looping_scene_actor` already has (remh0b review fix `5e12e569c5`, citing
"the computed pair macro covers such stores"). Every function stays MATCHING (`tools/diff.py` MATCH, `make check` byte-identical):
- st07 `func_80104520`: f0C/f0D += 0x18 and f0E/f0F += 0x14.
- st0b `func_80118580` and st0c `func_8010B684`: f0C/f0D += 0x11.
- st16 `func_80101804`: the countdown f0C/f0D -= 1 in states 3, 4, 5 and 6. The zero tests after it stay signed halfword cast reads
  (`*(s16 *)((u8 *)r + 0xC) == 0`): the asm sign-extends the stored value (`sll`), and the u16 read macro gives `andi v0,v0,0xffff`
  instead (4 differing lines, score 800; `(s16)STG_GET_BYTE_PAIR_HALF(...)` gives the same `andi`). Reads stay as they are (11-10).

New functests: `src/pc/functest/d16pairadd.h` (shared by `st07_func_80104520`, `st0b_Stg_turn_z_step`, `st0c_Stg_turn_z_step`) and
`st16_Stg_step_flight_actor_spawn_and_countdown` (states 3-5 with a non-zero result, state 6 both ways, `func_8002FEA4` through its recording hook). Each compares
the whole record window with a model and has no-carry/no-borrow, high-byte-only and spill controls. A hand byte-only mutant of each
function fails its test.

**Left (26 sites), each with no plain ruled form:**
- st10 `text.c` `Stg_hopper_bounce_drop`, st0c `text.c` `func_80102568` (A1 each): the hopper clears, no observation point (above).
- st14 `boss_and_lake_group.c` `func_8010E594` (A1, A2, C-wide-computed): carried (above).
- B (3): st00 `text_80111718.c` `func_801161D4`, st11 `text.c` `func_801005F4`, st14 `interactive_and_patrol_actors.c` `func_8010BC50`.
- C-wide compound `-= 1` over f0C..f0F (2): st04 `text.c` `func_80101C1C`, st10 `text.c` `func_80100C10`. No plain word-read macro
  over four bytes exists. `PS1_GET_BYTE_QUAD_WORD` is a ps1-split macro, so it would make these MATCHING functions FAKEMATCH.
- C-wide-computed over f0C..f0F (6 more): st04 `func_80101C1C`, st10 `func_80100C10` (`(rand() & 0x1F) + 0x10`), st06 `text.c`
  `func_801010E4` and `func_801011D8` (a source record's word), st0e `switches_and_objects.c` `func_8010BFB4` (a table entry), st00
  `text_80111718.c` `func_801132EC`. The computed rulings cover a pair and three fields, not four bytes. Only the ps1-split
  `PS1_SET_BYTE_QUAD_WORD` remains (sceneuse1 r5's st06 form), and it is a tier change (FAKEMATCH).
- C-prim (8): main `game_800485E4.c` `func_8005D298` (2) and `Map_backdrop_draw` (5), st01 `text.c` `func_80100A70` (1): computed
  primitive words.
- main `game_8006259C.c` `Island_map_reset` (2 C-wide): array members in the span (a typing pass).

After the pass: 26 sites in 16 functions, 12 files (E 0).

## m7-d16sweep8fix r1 (the 8 E sites back by hand)

The m7-d16sweep8 review (finding 1) held that a site `--classify` marks "by hand" stays, as the task brief said, so this round put the
eight E stores back to their BASE bodies in new commits (no history rewrite) and dropped their functests (`d16pairadd.h`,
`st07_func_80104520`, `st0b_Stg_turn_z_step`, `st0c_Stg_turn_z_step`, `st16_Stg_step_flight_actor_spawn_and_countdown`) and registry lines. The form question
(the computed-pair store `STG_SET_BYTE_PAIR_HALF` composed with the Q31 read macro `STG_GET_BYTE_PAIR_HALF`) is open with the user;
until it is ruled, these sites stay by hand, cast compound stores tagged `/* PS1-layout */`:

| file | line | function | store | `--classify` |
|---|---|---|---|---|
| st07 `src/ovl/st07/attract_demo.c` | 2559 | `func_80104520` | `*(u16 *)&r->f0C += 0x18` over f0C, f0D | E, by hand: a compound store reads the word (no allowed form) |
| st07 `src/ovl/st07/attract_demo.c` | 2560 | `func_80104520` | `*(u16 *)&r->f0E += 0x14` over f0E, f0F | E, same |
| st0b `src/ovl/st0b/lake_encounter.c` | 1394 | `func_80118580` | `*(s16 *)((u8 *)rec + 0x0C) += 0x11` over f0C, f0D | E, same |
| st0c `src/ovl/st0c/route_and_facing_actors.c` | 922 | `func_8010B684` | `*(s16 *)((u8 *)rec + 0x0C) += 0x11` over f0C, f0D | E, same |
| st16 `src/ovl/st16/flight_actors_fx.c` | 419, 428, 439, 457 | `func_80101804` | `*(s16 *)((u8 *)r + 0xC) -= 1` over f0C, f0D (states 3, 4, 5, 6) | E, same |

The r1 measurement stands as evidence for the ruling: with the composed form all four functions were `tools/diff.py` MATCH and
`make check` byte-identical (r1 commit `e0b0d2e741`), and st16's zero tests must stay signed halfword reads (r1 note above).

After the fix round (`devicelint --classify --summary`): 34 sites in 20 functions, 16 files (A1 3, A2 1, A-neg 0, B 3, C-wide 4,
C-wide-computed 7, C-prim 8, E 8), the pass's BASE count.

## m7-d16sweep9 r1 (swfix, 2026-11-24)

At BASE (`710eaf16d8`) `devicelint --classify --summary` counts 34 sites (20 functions, 16 files). The 8 class-E sites (st07
`func_80104520`, st0b `func_80118580`, st0c `func_8010B684`, st16 `func_80101804`) are the BASE bodies restored by m7-d16sweep8fix;
they stay by hand until the user rules on the form (question open since 2026-11-24 07:55; orchestrator 08:34).

- main `src/main/game_8006259C.c` `Island_map_reset` (2 C-wide): the classifier refused both ("fields of 1+3 bytes", "a field is an
  array") because `IslandMap` declared the lanes the word stores prove as `u8 spare1[3]` and `u8 spare6[2]`. Under the stored-pad-lane
  ruling (user 2026-11-19) they are now named byte fields (`spare1`..`spare3`, `spare6`, `spare7`; struct commit, `make check`
  byte-identical). The first word (step, spare1..spare3) goes through `PS1_SET_BYTE_QUAD` (`tools/diff.py` MATCH). The second word
  (mode, cursor, spare6, spare7) stays by hand: the `mode = 0 / 1` store after it rewrites `mode` with only a plain read of
  `D_800C1B62` between, so no fixture can tell the macro from a store of the other three bytes (the m7-d16sweep5 review's hopper rule,
  above). The classifier now names `PS1_SET_BYTE_QUAD` for it; the lever is the same as the hoppers'.
  Superseded by m7-devsweep6 r1, item D16(c): the second word now also uses `PS1_SET_BYTE_QUAD`, byte-identically.
  `Island_map_step.c` observes cursor and the spare bytes; mode is overwritten before observation, so a mode-byte mutant
  cannot be distinguished. That task explicitly permitted the mechanical replacement without a new mutant proof;
  the separate hopper deferral and its observation requirement remain in force.
- The other 24 non-E sites are unchanged from m7-d16sweep8 (its report's table): the two hopper clears (no observation point), st14
  `func_8010E594` (carried, orchestrator 2026-11-23 21:37), the 3 class-B sites (no plain covering layout, no macro), and the
  C-wide / C-wide-computed / C-prim sites the classifier marks "by hand" (no allowed form; the four-byte computed stores need a ruling
  or the ps1-split FAKEMATCH demotion, m7-d16sweep8's question).

## m7-d16classe1 r1 (swfix, 2026-11-24): the 8 E sites under the user's ruling

- **User 2026-11-24 10:30:** a compound halfword store over two adjacent real byte fields may be written
  `STG_SET_BYTE_PAIR_HALF(lo, hi, STG_GET_BYTE_PAIR_HALF(lo, hi) +- K)` (`docs/lane-rules-functions.md`, the 11-10 evening rulings).
  `tools/devicelint.py --classify` now prints that call for such a site (a constant K, `+=` or `-=`, two plain adjacent byte fields,
  aligned, no side effect in the base); every other compound store keeps "by hand: a compound store reads the word ...".
- The 8 sites of m7-d16sweep8 r1 are redone in new commits with its functests (`d16pairadd.h` and the four `stNN_func_*` files):
  st07 `func_80104520` (2), st0b `func_80118580`, st0c `func_8010B684`, st16 `func_80101804` (4). Each stays MATCHING
  (`tools/diff.py` MATCH, `make check` byte-identical); each functest passes and a hand byte-only mutant fails it.
- The st07 extentlint findings on `func_80104520` (`(u16 *)&r->f0C` / `&r->f0E` "reads past the field") are gone with the macro form.
- Census (`devicelint --classify --summary`): 33 sites (E 8) at the Step 0 merge, 25 (E 0) at the tip. The st16 zero tests stay
  `*(s16 *)` halfword reads (not D16 sites; the u16 read macro gives `andi` where the asm has `sll`, 4 lines).

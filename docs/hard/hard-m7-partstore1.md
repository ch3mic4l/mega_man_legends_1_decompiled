# m7-partstore1 r1 partial field stores

The retry pool is the 21 `ub-blocked:partial-field-store` rows from lane1's `functriage4.tsv`. Each row below records the census's `newest_row` and the disposition on this lane. A linked MATCH uses the normal PS1 build and `tools/diff.py --unit`.

## Kind 6 sprite handlers

`tools/families.py` finds seven 628 B copies and eight 660 B copies. The 628 B st09 copy belongs to farmhits. The st00 and st09 660 B copies are outside the pool.

The scratchpad +0x60 tables dispatch the 0x10C-byte slots in `func_80017210`. In st05, `D_8012DB2C[6]` selects `func_80121A48`, which uses `D_80132170` to dispatch the five states. The other overlays have the parallel tables and identical handler bodies for the two measured families. The states write halfwords at +0x90/+0x92/+0x94 and bytes at +0x96/+0x97. The outer handler passes the position to `func_800341BC` and queues it through `func_80051BAC` for the consumer `func_80051BE4`. The shape bytes follow the three coordinates. The source tables may supply wider values and the assignments narrow to the original byte width. The local record prefix ends at +0x98.

The 660 B speed test uses the existing halfwords +0x44, +0x46 and +0x48. The compiler combines the first two zero tests into the original word load and retains the +0x48 halfword load. The position copies use the existing `StgMove` members.

## Kind 0x37 variant initialization

In st14, scratchpad +0x58 provides `D_801144F4[0x37]` and its state table `D_801144C0`. The st1d counterparts are `D_801140A4[0x37]` and `D_80114090`. Main's `func_80016FD4` dispatches the 0x3C0-byte slots. The st14 and st1d state tables `D_80115B44` and `D_80114CC0` read and write the colour bytes at +0x64 through +0x66. The outer handlers `func_80108E68` and `func_80108498` maintain the adjacent sound latch. The initializer uses a named word store over those four byte fields. The descriptor flags at +0xC8 are stored and later read as a halfword for near-object registration.

The near-object position occupies +0x348 through +0x34F. The +0x350 damage word is read by `func_801091D8` and `func_80108808`, which use its low 24 bits for damage and its upper bits for flags. The typed hit prefix ends at +0x354. The stores at +0x384 and +0x386 use two existing byte members. The D7 pointer holds the address of the hit member across calls for the final damage store.

## Kind 0x13 hit reaction and ground check

The scratchpad +0x60 dispatch selects `D_8011CDD8[0x13]` in st09 and `D_8010F624[0x13]` in st0e. The state tables `D_8011E314` and `D_801103FC` lead to the per-frame updates, which call the hit and ground helpers and run the f09 states from `D_8011E32C` and `D_80110414`. The +0xCC group starts with phase and turn-direction bytes and three halfword timers. The hit reaction writes +0xD4, and state 6 (`func_80116AB8` / `func_80106D34`) decrements that halfword. State 0 writes the separate heading at +0xD6, which state 1 reads. The chase helper `func_8003648C` receives the +0xD8 block.

The ground check updates the word at +0xEC. Its historical census row groups it with the hit reaction, whose halfword store is at +0xD4. The hit bearing at +0x100 is an eight-byte vector, including the final halfword read by `func_80031F84`. Near-object registration reads the halfword at +0x108 and independent turn code uses the adjacent signed halfword at +0x10A. The record ends at +0x10C. For the st09 ground helper, retaining a typed pointer to the +0xCC group across the ground-height call restored the saved-register shape and the 268 B match.

## st0d animation preview

Scratchpad +0x58 points at `D_8010BC98`. Kind 0x55 selects `D_8010BC74`, whose handler `func_80109BB0` dispatches the init and update through `D_8010E4D4`. The main pool has 0x3C0-byte slots. The update `func_80109A38` loads and stores the +0x360 selector as a byte, and the initializer clears that same byte. On input the update cycles through four selectors and passes the selected byte to `func_800322A8`. The shared animation and movement helpers use other fields of the same slot. Both handlers were linked and compared.

## Question 5

st17 `func_80106B70` remains FUNCTIONAL. In state 4, four cases write values 1–4 to scene byte +0x07, the high byte of the shared `SceneRec.f04` state word. `func_8001DDE4` clears the word through `D_800C4C4C`, and other main and overlay scene handlers share this record. The st17 actor kind cannot establish a different layout for the global scene record. A declared shared state representation and a ruling on the overlapping byte and word uses are needed. The historical body also reaches a separate +0x4E0 script block through a cast. The original linked MATCH used the byte store documented in [the earlier code-generation log](hard-m7-cgen1g.md#unchanged).

## Lane6 overlap

Both lanes use `include/ovl/stgrec.h`. The common layout splits at +0x2C, +0x38 and +0x48 agree with lane6 through `3b3e841b0`, which adopted the common macros. Lane6’s turning-gate kind in `16954946b` uses a different record. The kind 6 fields at +0x90, the kind 0x37 colour and hit fields, and the kind 0x13 motion fields are separate from the lane6 types. The branch-change check uses both a difference from master and a non-merge commit on the file. The two exclusions are in farmhits.

## Retry dispositions

| Function | Target bytes | Census source | Disposition | Form or hold | Comparison |
|---|---:|---|---|---|---|
| `st00:func_8010F674` | 628 | [hard-m7-fakematch3.md:15](hard-m7-fakematch3.md#m7-fakematch3-the-unwritten-pad-ruling-and-the-matching-siblings-that-hold-forms-refused-since-swfix-2026-11-16) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad) | linked MATCH |
| `st05:func_80121D68` | 628 | [hard-m7-union1.md:77](hard-m7-union1.md#s1-and-s2-declared-type-union-linked) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7) | linked MATCH |
| `st05:func_801220E8` | 660 | [hard-m7-union1.md:122](hard-m7-union1.md#r1-the-recommendation-is-withdrawn) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st06:func_8011D4AC` | 628 | [hard-m7-fakematch3.md:25](hard-m7-fakematch3.md#m7-fakematch3-the-unwritten-pad-ruling-and-the-matching-siblings-that-hold-forms-refused-since-swfix-2026-11-16) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D12) | linked MATCH |
| `st06:func_8011D82C` | 660 | [hard-m7-fakematch4.md:22](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st09:func_80112E7C` | 628 | [hard-m7-matchsweep1.md:32](hard-m7-matchsweep1.md#full-linked-check-of-the-measured-bodies-m7-matchsweep1fix-r1) | excluded | branch-changed: farmhits `c070e1a72` in `src/ovl/st09/slam_and_throwables.c` | excluded |
| `st09:Stg_start_hit_knockback` | 220 | [hard-m7-retry28b.md:39](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7) | linked MATCH |
| `st09:func_801161E0` | 268 | [hard-m7-retry28b.md:39](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | FAKEMATCH | Kind 0x13 ground flags (D7); typed member address retained | linked MATCH. Direct form: 11 differing lines (score 453), 260/268 B |
| `st0a:func_80111C3C` | 628 | [hard-m7-cgenpat1.md:100](hard-m7-cgenpat1.md#3-the-pattern-a-block-boundary-that-cc1-removes-after-scheduling) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad) | linked MATCH |
| `st0a:func_80111FBC` | 660 | [hard-m7-fakematch4.md:23](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st0b:func_80110B5C` | 628 | [hard-m7-fakematch4.md:19](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7) | linked MATCH |
| `st0b:func_80110EDC` | 660 | [hard-m7-fakematch4.md:24](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st0d:func_80109944` | 244 | [hard-m7-matchsweep2.md:40](hard-m7-matchsweep2.md#pair-macro-rewrites-that-stay-functional) | MATCHING | Kind 0x55 selector; renamed `St0d_animation_preview_init` | linked MATCH |
| `st0e:Stg_start_hit_knockback` | 220 | [hard-m7-union1.md:42](hard-m7-union1.md#excluded-rows-13-open-on-a-lane-branch) | FAKEMATCH | Kind 0x13 hit countdown and bearing (D7) | linked MATCH |
| `st13:func_80102600` | 660 | [hard-m7-fakematch4.md:25](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st14:Stg_actor_variant_init` | 408 | [hard-m7-union1.md:45](hard-m7-union1.md#excluded-rows-13-open-on-a-lane-branch) | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7) | linked MATCH |
| `st14:func_8010FDB0` | 628 | [hard-m7-fakematch4.md:20](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 628 B sprite family (frame-pad, D7) | linked MATCH |
| `st14:func_80110130` | 660 | [hard-m7-fakematch4.md:26](hard-m7-fakematch4.md#m7-fakematch4-the-fakematch-found-work-of-fakematch23-swfix-2026-11-17) | FAKEMATCH | Kind 6, 660 B sprite family (frame-pad) | linked MATCH |
| `st17:func_80106B70` | 804 | [hard-m7-typefields2.md:52](hard-m7-typefields2.md#other-screened-rows) | FUNCTIONAL | Question 5: overlapping byte and scene-state word at +0x07 | historical cast-store MATCH |
| `st19:func_801039B8` | 388 | [hard-m7-union1.md:46](hard-m7-union1.md#excluded-rows-13-open-on-a-lane-branch) | excluded | branch-changed: farmhits `44af96fec` in `src/ovl/st19/near_actors_and_gun_foes.c` | excluded |
| `st1d:Stg_actor_variant_init` | 408 | [hard-m7-retry28b.md:37](hard-m7-retry28b.md#misses-each-keeps-its-functional-form-and-functest) | FAKEMATCH | Kind 0x37 colour/latch and damage store (D7) | linked MATCH |

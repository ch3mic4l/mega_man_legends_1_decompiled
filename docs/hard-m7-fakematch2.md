# m7-fakematch2: the 42 other FUNCTIONAL functions that match as written (swfix, 2026-11-16)

The item-5 list of m7-fakematch1 (`tools/functriage.py --measure`: MATCH as written, devicelint style rules only, no D10 comment
finding; st19 `func_801141F4` / `func_801158C4` were already out on a cast/view hard row). Each body was read for UB-class casts
(the excluded classes of `docs/lane-rules.md`, "FAKEMATCH", win) and for a registered functest (a FAKEMATCH keeps its functest;
`tools/fakematch.py --check` needs the row). A promoted function's body is the FUNCTIONAL body unchanged; `make check` green.
This table is each function's newest hard row.

| unit | function | B | result | reason |
|---|---|---:|---|---|
| st04 | `func_80102E34` | 364 | FAKEMATCH (m7-fakematch2), `countdown-row` | the countdowns row pointer formed before rand(); StgChoiceTail is the typed tail view (11-09) |
| st0a | `func_801056F0` | 364 | FAKEMATCH (m7-fakematch2), `countdown-row` | as st04 |
| st12 | `func_801027E0` | 364 | FAKEMATCH (m7-fakematch2), `countdown-row` | as st04 |
| st0f | `func_80101C4C` | 364 | FAKEMATCH (m7-fakematch2), `countdown-row` | as st04, StgSubTail view |
| st1c | `func_801010C0` | 364 | FAKEMATCH (m7-fakematch2), `countdown-row` | as st0f |
| st0d | `Stg_entry_setup` | 364 | FAKEMATCH (m7-fakematch2), `F354` | the early table-word pointer; the STAGE_RECT_* reads are the stgrect.h raw-table macros |
| st0f | `Stg_entry_setup` | 324 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st14 | `Stg_entry_setup` | 352 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st15 | `Stg_entry_setup` | 356 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st16 | `Stg_entry_setup` | 356 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st17 | `Stg_entry_setup` | 360 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st18 | `Stg_entry_setup` | 356 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st1c | `Stg_entry_setup` | 324 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st1d | `Stg_entry_setup` | 360 | FAKEMATCH (m7-fakematch2), `F354` | as st0d |
| st1e | `Stg_entry_setup` | 368 | FAKEMATCH (m7-fakematch2), `F354, addr-across-call` | as st0d, plus the rect x-byte pointer formed before func_80022FD4 |
| st08 | `func_80108D18` | 472 | FAKEMATCH (m7-fakematch2), `parked-const` | the zero `turn` in an s16 local; `*(s8 *)&Game_stage` is a character-type read (defined) |
| st17 | `func_80108A28` | 256 | FAKEMATCH (m7-fakematch2), `D7` | the f4E0 cursor held across two calls that take it as void * / another type; StgMove is the shared motion-prefix view |
| st19 | `func_80114DAC` | 180 | FAKEMATCH (m7-fakematch2), `D7` | the f4E0 address read at the top and passed once after two calls |
| main | `func_80035508` | 232 | FUNCTIONAL | UB class: word stores of 0 at +0xBC/+0xC0 over the SVECTOR that gte_ldv0 reads (a cast word store over halfwords) |
| shl_09 | `Shl09_spawn_forward_effect` | 244 | FUNCTIONAL | the local word/halfword union (refused 11-09) is no allowed class; no functest row |
| st00 | `Stg_entry_setup` | 524 | FUNCTIONAL | UB class: `*(u32 *)((u8 *)pl + 8) = 0` over kind, f09 and the pad (D16) |
| st02 | `func_80105AB8` | 368 | FUNCTIONAL | UB class: the MATRIX set by word stores over its halfwords |
| st03 | `func_8010AA28` | 356 | FUNCTIONAL | D7 only, but no functest row to keep (FUNCTIONAL by the device-C rule, no functest); needs a functest first |
| st03 | `func_8010AB8C` | 368 | FUNCTIONAL | as st03 `func_8010AA28` |
| st05 | `func_80101420` | 712 | FUNCTIONAL | UB class: PS1_RESIDUE stack word read by the callee (unset-local); PlSavedMotionArr views of PL_WORK |
| st05 | `func_8010CE38` | 396 | FUNCTIONAL | D7 only, no functest row (as st03) |
| st05 | `func_80116668` | 256 | FUNCTIONAL | UB class: `*(StgPos *)((u8 *)obj + 0x364) = obj->pos`, the whole StgPos copy through a view (11-10) |
| st05 | `func_8012C344` | 432 | FUNCTIONAL | the D_800C1BA0 view 8 bytes into a Row16 element (D8): no allowed class, an overlapping view |
| st05 | `func_8012C6A0` | 400 | FUNCTIONAL | as st05 `func_8012C344` |
| st06 | `func_8011146C` | 1232 | FUNCTIONAL | UB class: `*(u32 *)((u8 *)r + 0x364)`, a word read over f364/f366 (cast-read) |
| st06 | `Stg_linked_slot_create` | 276 | FUNCTIONAL | narrow-param (excluded class); no functest row |
| st0b | `func_8010B118` | 368 | FUNCTIONAL | UB class: `*(u32 *)(scene + 0x24)` reads the `u8 D_800C4C48[]` object as a word (as fakematch1's SceneRec cast) |
| st0d | `func_80102B14` | 236 | FUNCTIONAL | the StgEnt18 view used for one field (11-10: FUNCTIONAL); a view over StgRec past f180 |
| st0d | `func_8010BB48` | 264 | FUNCTIONAL | UB class: `((u32 *)&p)[0..1]` word reads over the halfwords of p, and PS1_RESIDUE(p.w) (unset-local) |
| st0e | `func_8010B6D0` | 208 | FUNCTIONAL | D7 only, no functest row (as st03) |
| st0e | `func_8010B9D0` | 628 | FUNCTIONAL | UB class: `*(u32 *)((u8 *)rec + 0x48)` over StgRec's s16 f48/f4A (cast-read); no functest row |
| st13 | `func_80107340` | 208 | FUNCTIONAL | D7 only, no functest row (as st03) |
| st13 | `func_80107640` | 628 | FUNCTIONAL | as st0e `func_8010B9D0` |
| st14 | `func_80103810` | 208 | FUNCTIONAL | D7 only, no functest row (as st03) |
| st14 | `func_80103B10` | 628 | FUNCTIONAL | as st0e `func_8010B9D0` |
| st1d | `func_80113238` | 1080 | FUNCTIONAL | UB class: `*(u32 *)(grp + 0x18) = 0` over the SVECTOR f320 (D16) |
| support | `func_801D9388` | 380 | FUNCTIONAL | UB class: `D_801DC212[0x44]` reaches the separate object D_801DC29A (bound-overrun) |

## m7-stgapply76 r1: correction to the st1d tier history

The st1d `Stg_entry_setup` F354 body was demoted FAKEMATCH → FUNCTIONAL by
`ac1a707af3` (m7-stgapply74fix r1). Its body and registered equivalence fixture
were kept. The group-87 rename omitted its declaration header until a later
commit, so the original promotion-history proof no longer passed. This records
the demotion explicitly; it does not promote the function again.

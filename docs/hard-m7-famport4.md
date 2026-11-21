# m7-famport4 retry figures

Step 0: all 25 famport3 ranked bodies remeasured with `tools/diff.py FUNC --unit UNIT --nonmatching` after the opening merge (already up to date). No source changes preceded this table. Compiler settings and callee signatures remain unchanged.

## Merged baseline inventory

| Function | Overlay | Lines off | Built/expected B | Family copies | Prior attempts |
|---|---|---:|---:|---|---|
| `Stg_entry_setup` | st0c | 0 | 464/464 | No exact family in survey | famport1..3: Entry; see prior retry notes below |
| `func_80109324` | st0d | 0 | 164/164 | `st0a:func_801091F0`, `st0b:func_8010AB6C`, `st0d:func_80109324`, `st17:func_801028D0`, `st17:func_80106848` | famport1..3: Spark; see prior retry notes below |
| `func_801085AC` | st0d | 7 | 428/428 | `st0a:Stg_row_table_alloc`, `st0b:Stg_row_table_alloc`, `st0d:Stg_row_table_alloc`, `st17:Stg_row_table_alloc` | famport1..3: Rows; see prior retry notes below |
| `func_801042D0` | st0d | 22 | 364/372 | `st0b:func_80111E90`, `st0d:func_801042D0` | famport1..3: Aim; see prior retry notes below |
| `func_80106D00` | st11 | 29 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | famport1..3: Effects; see prior retry notes below |
| `func_801083C4` | st0c | 30 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | famport1..3: Effects; see prior retry notes below |
| `func_801080E8` | st10 | 30 | 244/260 | `st0a:func_8010B444`, `st0c:func_801083C4`, `st10:func_801080E8`, `st11:func_80106D00` | famport1..3: Effects; see prior retry notes below |
| `func_80107C1C` | st0c | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | famport1..3: Actor init; see prior retry notes below |
| `func_80107940` | st10 | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | famport1..3: Actor init; see prior retry notes below |
| `func_80106558` | st11 | 38 | 368/316 | `st0a:func_8010AC9C`, `st0c:func_80107C1C`, `st10:func_80107940`, `st11:func_80106558` | famport1..3: Actor init; see prior retry notes below |
| `func_8010B6E8` | st0d | 90 | 492/660 | `st0b:func_80115BCC`, `st0d:func_8010B6E8` | famport1..3: Vector packet; see prior retry notes below |
| `func_801084C8` | st0c | 109 | 512/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | famport1..3: Pitch; see prior retry notes below |
| `func_801081EC` | st10 | 109 | 512/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | famport1..3: Pitch; see prior retry notes below |
| `func_80106E04` | st11 | 109 | 512/456 | `st0a:func_8010B548`, `st0c:func_801084C8`, `st10:func_801081EC`, `st11:func_80106E04` | famport1..3: Pitch; see prior retry notes below |
| `func_80108028` | st0c | 144 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | famport1..3: Shooter; see prior retry notes below |
| `func_80107D4C` | st10 | 144 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | famport1..3: Shooter; see prior retry notes below |
| `func_80106964` | st11 | 144 | 832/716 | `st0a:func_8010B0A8`, `st0c:func_80108028`, `st10:func_80107D4C`, `st11:func_80106964` | famport1..3: Shooter; see prior retry notes below |
| `func_8010B29C` | st0d | 145 | 408/620 | `st0b:func_80115780`, `st0d:func_8010B29C` | famport1..3: Scalar packet; see prior retry notes below |
| `func_8010695C` | st0c | 182 | 1216/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | famport1..3: Turn timers; see prior retry notes below |
| `func_80106680` | st10 | 182 | 1216/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | famport1..3: Turn timers; see prior retry notes below |
| `func_80105298` | st11 | 182 | 1216/1328 | `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298` | famport1..3: Turn timers; see prior retry notes below |
| `func_80108040` | st0d | 200 | 1000/1064 | No exact family in survey | famport1..3: Camera; see prior retry notes below |
| `func_80106FAC` | st0c | 255 | 1248/804 | `st0a:Stg_turning_actor_fire_burst`, `st0c:Stg_turning_actor_fire_burst`, `st10:Stg_turning_actor_fire_burst`, `st11:Stg_turning_actor_fire_burst` | famport1..3: Attack; see prior retry notes below |
| `func_80106CD0` | st10 | 255 | 1248/804 | `st0a:Stg_turning_actor_fire_burst`, `st0c:Stg_turning_actor_fire_burst`, `st10:Stg_turning_actor_fire_burst`, `st11:Stg_turning_actor_fire_burst` | famport1..3: Attack; see prior retry notes below |
| `func_801058E8` | st11 | 255 | 1248/804 | `st0a:Stg_turning_actor_fire_burst`, `st0c:Stg_turning_actor_fire_burst`, `st10:Stg_turning_actor_fire_burst`, `st11:Stg_turning_actor_fire_burst` | famport1..3: Attack; see prior retry notes below |

Prior rejected forms and searches: `docs/hard-m7-famport1.md`, `docs/hard-m7-famport2.md`, and `docs/hard-m7-famport3.md` (Fresh probes and rejected forms). Rows already searched in j451: zero requires unexplained store reordering/counter timing. Entry j450 and Spark devsweep2 searches are not repeated. Aim retains its actual three-argument row allocator. Effects previously rejected memset and named-byte variants; actor init previously rejected broad memset.

## Fresh probes

- **Rows:** natural header order 0,2,3,4, with counter increments following the entry stores and row-counter initialization beside its loop, gives 14 lines, 428/428 B (score 93 versus 35). Restored. No repeat of j451, whose zero-line devices remain rejected.
- **Aim:** clearing the four actual control words at +0xBC..+0xC8 with memset gives 27 lines, 368/372 B (score 1448 versus 548). Restored; the allocator retains its real three-argument signature.
- **Effects:** the missing 16 B is the net of two aligned memcpy expansions (four instructions each instead of the original eight) and the eight-byte reset loop (six instructions instead of two stores). A typed inline conversion from SVECTOR to StgPos preserves all four halfwords, including pad, using memcpy with the real destination extent. It serves both position copies and produces the original unaligned copy instructions. Retain the byte reset loop: named-byte reset was a prior dead end; memset and new zero-image variants introduce calls, loads or extra stores and are discarded. Typed-copy-only results: 17/17/16 lines in st0c/st10/st11, 276/260 B; scores 1050/1050/1045 versus 3450/3450/3445.
- **Actor init:** copying the real flag word into the first four bytes of the existing eight-byte StgSub with memcpy replaces the three field-unpack stores without aliasing or changing the remaining halfwords. All three owned copies: final 27 lines, 352/316 B, score 2745 versus 3595. The preliminary stale-ELF comparison reported 23 lines/2725. Individual word clears, local zero images and inline clear helpers all worsen the result and are discarded.
- **Vector packet:** inlining the existing real packet constructor gives 82 lines, 644/660 B, score 5052 versus 7490. It copies x/y with memcpy and reads only vz; the untouched SVECTOR pad is never read.
- **Scalar packet:** simply inlining the scalar constructor gives 128 lines, 540/620 B but a worse score (12510 versus 12225), so it is discarded. A complete SVECTOR with x/y/z initialized and the same inline vector constructor gives 142 lines, 552/620 B, score 11140. The retained form additionally reads the signed table offset through PS1 address translation and memcpy (the fixture covers -128..127, including words before the named base), avoiding negative indexing on the C extern array: 128 lines, 560/620 B, final score 11020 (10740 before relinking). Both packet bodies now share one constructor. Padding remains unread and the undefined assembly packet halfword remains defined as zero.

No new permuter search: the only eligible body within eight lines is Rows, already searched. Entry and Spark retain their recorded device blocks.

## Prior family work and remaining differences

The inventory's family names refer to these earlier attempts; no search is repeated here:

- Entry/Spark: famport3's loaded-word/real-rectangle and XY/UV grouping probes worsened the result; the recorded scheduling devices still block promotion even at zero lines.
- Rows/Aim/Effects/Actor init: the prior typed row objects, shift-for-multiply, memset/named-byte resets and broad actor clears are summarized above. Rows still differs in header-store and counter scheduling; Aim has argument setup and register scheduling differences.
- Pitch: famport3 replaced field packing with memcpy of the real subrecord word; widening target/current had mixed metrics. This round's typed StgSub pointer, reused for read and write, gives 119 lines, 556/456 B (versus 109, 512/456) and is discarded.
- Vector/scalar packets: famport3's complete-vector constructor improved the vector body; sharing its non-inlined path made the scalar size farther from target. This round inlines the real shared constructor. Remaining differences include register/stack allocation and the defined zero packet halfword in place of unspecified assembly stack data; no parked constants or uninitialized read is added.
- Shooter: famport3's semantic scopes tied the body; no fresh source probe this round. The defined vector copies and call setup remain. Effects' typed copy helper is confined to that family.
- Turn timers: famport3 used the real StgSub2E8 layout and signed timers. This round's inlined complete-vector turn bridge gives 292 lines, 1724/1328 B (versus 182, 1216/1328) and is discarded; the real callee prototype is unchanged.
- Camera: famport3 preserved two turn calls and reloads while testing the signed first halfword; no fresh source probe this round. Argument/vector copies and call setup remain.
- Attack: famport3's semantic scopes worsened its score; no fresh source probe this round. Defined position/fixed-point copy bridges remain; no overlapping record cast or artificial frame local is used.

Effects retain the byte reset loop, which differs from the assembly's two stores. Actor init retains the original defined clears; its real four-byte flag copy removes part of the excess field-unpack code. Every improved body stays FUNCTIONAL; none reached a device-free MATCH. Only the owned st0c/st0d/st10/st11 copies changed. Foreign copies, famport3 exclusions and all task-prohibited functions remain untouched.

## Focused validation

The existing independent assembly-derived fixtures are retained. Each effects fixture passes 1,496 checks; the actor initializer fixture exercises all four registered copies and passes 513 checks; vector and scalar packets pass 715 and 716 checks respectively. The scalar model covers every signed table index and excludes the assembly's unspecified stack halfword while checking the chosen zero extension. Production mutants are compiled into the real bodies, then restored: effects state 2 to 3 (213 failures), actor flag-copy width 4 to 3 (64 failures), vector radial coefficient 100 to 101 (662 failures), and scalar vertical coefficient 40 to 41 (374 failures). Restored sources are rebuilt and their focused fixtures rerun before committing.

Normal and sanitizer whole-tree farm results are recorded in `.team/m7-famport4-r1-report.md` for the exact final SHA. No prior farm job is reused.

## Final figures

All 25 final measurements use the retained tree after `make check` refreshed the linked overlay ELFs. Sizes are baseline -> final / expected.

| Function | Overlay | Start lines | End lines | Form | Built B | What differs / outcome |
|---|---|---:|---:|---|---:|---|
| `Stg_entry_setup` | st0c | 0 | 0 | FUNCTIONAL | 464 -> 464 / 464 | Recorded device; skipped. |
| `func_80109324` | st0d | 0 | 0 | FUNCTIONAL | 164 -> 164 / 164 | Recorded device; skipped. |
| `func_801085AC` | st0d | 7 | 7 | FUNCTIONAL | 428 -> 428 / 428 | Natural header order worse; restored; prior j451 devices rejected. |
| `func_801042D0` | st0d | 22 | 22 | FUNCTIONAL | 364 -> 364 / 372 | Grouped control-word clear worse; restored. |
| `func_80106D00` | st11 | 29 | 16 | FUNCTIONAL | 244 -> 276 / 260 | Typed position copies retained; reset loop remains. |
| `func_801083C4` | st0c | 30 | 17 | FUNCTIONAL | 244 -> 276 / 260 | Typed position copies retained; reset loop remains. |
| `func_801080E8` | st10 | 30 | 17 | FUNCTIONAL | 244 -> 276 / 260 | Typed position copies retained; reset loop remains. |
| `func_80107C1C` | st0c | 38 | 27 | FUNCTIONAL | 368 -> 352 / 316 | Real subrecord word copy retained; clear/call scheduling remains. |
| `func_80107940` | st10 | 38 | 27 | FUNCTIONAL | 368 -> 352 / 316 | Real subrecord word copy retained; clear/call scheduling remains. |
| `func_80106558` | st11 | 38 | 27 | FUNCTIONAL | 368 -> 352 / 316 | Real subrecord word copy retained; clear/call scheduling remains. |
| `func_8010B6E8` | st0d | 90 | 82 | FUNCTIONAL | 492 -> 644 / 660 | Inline real constructor retained; register/stack scheduling remains. |
| `func_801084C8` | st0c | 109 | 109 | FUNCTIONAL | 512 -> 512 / 456 | Real subrecord-pointer probe worse; restored. |
| `func_801081EC` | st10 | 109 | 109 | FUNCTIONAL | 512 -> 512 / 456 | Real subrecord-pointer probe worse; restored. |
| `func_80106E04` | st11 | 109 | 109 | FUNCTIONAL | 512 -> 512 / 456 | Real subrecord-pointer probe worse; restored. |
| `func_80108028` | st0c | 144 | 142 | FUNCTIONAL | 832 -> 832 / 716 | No fresh probe; defined vector-copy bridges remain. |
| `func_80107D4C` | st10 | 144 | 142 | FUNCTIONAL | 832 -> 832 / 716 | No fresh probe; defined vector-copy bridges remain. |
| `func_80106964` | st11 | 144 | 142 | FUNCTIONAL | 832 -> 832 / 716 | No fresh probe; defined vector-copy bridges remain. |
| `func_8010B29C` | st0d | 145 | 128 | FUNCTIONAL | 408 -> 560 / 620 | Shared inline vector constructor and PS1 table translation retained; register/stack scheduling remains. |
| `func_8010695C` | st0c | 182 | 182 | FUNCTIONAL | 1216 -> 1216 / 1328 | Inlined turn bridge worse; restored. |
| `func_80106680` | st10 | 182 | 182 | FUNCTIONAL | 1216 -> 1216 / 1328 | Inlined turn bridge worse; restored. |
| `func_80105298` | st11 | 182 | 182 | FUNCTIONAL | 1216 -> 1216 / 1328 | Inlined turn bridge worse; restored. |
| `func_80108040` | st0d | 200 | 200 | FUNCTIONAL | 1000 -> 1000 / 1064 | No fresh probe; defined vector/argument bridges remain. |
| `func_80106FAC` | st0c | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | No fresh probe; defined position/fixed-point bridges remain. |
| `func_80106CD0` | st10 | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | No fresh probe; defined position/fixed-point bridges remain. |
| `func_801058E8` | st11 | 255 | 255 | FUNCTIONAL | 1248 -> 1248 / 804 | No fresh probe; defined position/fixed-point bridges remain. |

## Remaining eligible ranking

No promotions. The zero-line device forms are listed separately: st0c `Stg_entry_setup` (464/464 B) and st0d `func_80109324` (164/164 B). They are blocked by the recorded devices and are not automatic promotion candidates.

| Lines off | Overlay | Function | Built/expected B | Family |
|---:|---|---|---:|---|
| 7 | st0d | `func_801085AC` | 428/428 | Rows |
| 16 | st11 | `func_80106D00` | 276/260 | Effects |
| 17 | st0c | `func_801083C4` | 276/260 | Effects |
| 17 | st10 | `func_801080E8` | 276/260 | Effects |
| 22 | st0d | `func_801042D0` | 364/372 | Aim |
| 27 | st0c | `func_80107C1C` | 352/316 | Actor init |
| 27 | st10 | `func_80107940` | 352/316 | Actor init |
| 27 | st11 | `func_80106558` | 352/316 | Actor init |
| 82 | st0d | `func_8010B6E8` | 644/660 | Vector packet |
| 109 | st0c | `func_801084C8` | 512/456 | Pitch |
| 109 | st10 | `func_801081EC` | 512/456 | Pitch |
| 109 | st11 | `func_80106E04` | 512/456 | Pitch |
| 128 | st0d | `func_8010B29C` | 560/620 | Scalar packet |
| 142 | st0c | `func_80108028` | 832/716 | Shooter |
| 142 | st10 | `func_80107D4C` | 832/716 | Shooter |
| 142 | st11 | `func_80106964` | 832/716 | Shooter |
| 182 | st0c | `func_8010695C` | 1216/1328 | Turn timers |
| 182 | st10 | `func_80106680` | 1216/1328 | Turn timers |
| 182 | st11 | `func_80105298` | 1216/1328 | Turn timers |
| 200 | st0d | `func_80108040` | 1000/1064 | Camera |
| 255 | st0c | `func_80106FAC` | 1248/804 | Attack |
| 255 | st10 | `func_80106CD0` | 1248/804 | Attack |
| 255 | st11 | `func_801058E8` | 1248/804 | Attack |

No fresh retry reached the shooter (142 lines each), camera (200), or attack (255 each) families. The other listed families were retried or explicitly skipped for prior device blocks. No decision-gate change is requested.

The unchanged shooter definitions measure 142 rather than the baseline 144 lines after preceding bodies move and the ELF is refreshed. Their source bodies and 832 B sizes are unchanged; this is not counted as a retained improvement. The final linked-ELF figures above are authoritative over preliminary probe figures.

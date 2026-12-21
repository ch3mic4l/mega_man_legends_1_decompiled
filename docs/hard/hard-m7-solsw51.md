# m7-solsw51 r1: FUNCTIONAL-to-MATCHING retries

Base: `6b31b3403`. Result: **0 promoted / 7 fresh misses / 9 untried conversion forms**.
All 16 pool members were scored and history-screened. They are already FUNCTIONAL;
there was no untouched ASM member to convert. Every source trial was restored exactly.
No compiler setting, declaration, record type, fixture, claim row or foreign source
change is retained. No permuter, farm test or local PC test ran.

The seven pool files use configured `-G0 -O2`: overlays use the overlay default,
and main `game_8002C794.c` / `title_menu_draw.c` have established D1 file overrides.
The brief's two optional D1 probes are outside this pool and were not exercised.
The legacy compiler produced no assembly inside the sandbox; approved execution
outside it completed all measurements with the configured pipeline unchanged.

## Initial census

Initial measurements used `tools/diff.py FUNC --unit UNIT --nonmatching` with the
current linked ELF and generated expected objects. A baseline MATCH is not a
promotion: both zeroes retain refused D7 pointers. Size is generated / expected B.

| Unit | Function | Lines / score | Size B | Result and history screen |
| --- | --- | ---: | ---: | --- |
| st09 | `func_801179AC` | 105 / 3746 | 1216 / 1216 | Fresh arithmetic-association trials; miss. `hard-m7-solsw12`, `hard.md` watch-family notes. |
| st09 | `func_80118704` | 32 / 1322 | 376 / 372 | Untried: original effect copy consumes unwritten stack halfword; defined C initializes it. `hard-m7-solsw12`, `hard-ptrorder`. |
| st09 | `func_80118DC0` | 6 / 30 | 512 / 512 | Untried: prior typed flag pair was explicitly rejected; the early +0x2C address still has one late use. `hard-m7-solsw12` review r1. |
| st09 | `func_801196C0` | 180 / 8777 | 880 / 924 | Fresh position-subobject and allocation-loop forms; miss. `hard-m7-solsw12`, `hard-m7-stagebig1`. |
| st09 | `func_8011A09C` | 151 / 6557 | 892 / 932 | Fresh position-subobject and allocation-loop forms; miss. `hard-m7-solsw12`, `hard-m7-stagebig1`. |
| st1d | `func_8010D27C` | 9 / 45 | 424 / 424 | Untried: rejected ReactionTail/VariantTail promotion does not supply a second honest saved-pointer use. `hard-m7-solsw16`, `hard-m7-stagesingle4`. |
| main | `func_8002C794` | 64 / 2170 | 304 / 312 | Fresh complete-arm duplication, real first field, count union and disjoint reuse; miss. `hard-m7-mainretry3`, `hard-m7-mainsecond2`. |
| main | `func_8002C8CC` | 47 / 1858 | 320 / 324 | Fresh height-store and complete-tail arm duplication; miss. `hard-m7-mainretry3`. |
| main | `Shadow_draw_queued_quad` | 7 / 433 | 984 / 968 | Untried: four original GTE-input padding halfwords are unwritten; deleting their initialization is UB. `hard-m7-retry4a`. |
| st1d | `Stg_actor_reaction_begin` | 0 / 0 | 180 / 180 | Untried: matching body retains a one-use reaction address across the animation call. Earlier manufactured two-field view was rejected. `hard-m7-solsw16`. |
| st1d | `func_8010E278` | 5 / 25 | 268 / 268 | Untried: early +0x348 pointer serves only f382. `hard-m7-solsw16`, `hard-m7-solsw32`. |
| st08 | `func_80103ED0` | 38 / 704 | 540 / 552 | Untried: wait-table address survives opaque calls for one read; duplicated address assignment does not remove D7/F354. `hard-m7-retry7c`, `hard-m7-solsw20`. |
| st08 | `func_80105F1C` | 4 / 310 | 416 / 420 | Fresh complete bounce and sound branches using the genuine StgSubHit plus its typed pass; miss. `hard-m7-solsw3`, `hard-m7-solsw20`. |
| main | `Title_menu_tabs_draw` | 25 / 1115 | 1360 / 1364 | Fresh complete tab-link and plate-link branch duplication; miss. `hard-m7-maintwelfth1`, `hard-m7-mainbig5`. |
| shl_06 | `func_800D8854` | 50 / 2836 | 544 / 536 | Untried: original 0x60 frame versus defined scalar 0x28 frame; no single meaningful original sibling establishes the whole unused slot. `.team/prior/hard-m7-solsw14`, `hard-m7-leftover1`. |
| st0e | `func_80100BAC` | 0 / 0 | 252 / 252 | Untried: early +0x500 address survives calls for one typed argument pass. `hard-m7-solsw11`, `.team/prior/hard-m7-solsw21`. |

## Fresh forms

Trials used `--nonmatching --by-name`, with a same-mode control for each function;
source edits make the linked ELF stale. These figures are not directly comparable
to the address-resolved initial census. No scratch verdict is called MATCHING.

### st08 `func_80105F1C`

The existing StgSubHit pointer reads `hits` and is passed without a cast to
`func_80105B9C`. Instead of repeating the earlier independent-store permutations,
split the depth and collision conditions into complete bounce arms (11-02 complete
arms, field plus typed pass). All engine calls and callback-visible reads remain.

| Form | Lines / score | Size B |
| --- | ---: | ---: |
| Same-mode control | 4 / 310 | 416 / 420 |
| Separate depth/collision bounce arms | 20 / 1360 | 452 / 420 |
| Also split the sound-choice call into arms | 18 / 1160 | 448 / 420 |

No form retained. Earlier typed-pointer-only, alias-pointer and store-order forms
were not repeated.

### st09 `func_801179AC`

Keep the source's loads and calls, and reassociate the edge mask as ordinary
unsigned arithmetic. This does not repeat the logged explicit edge-before-bit
statement-order trials, typed watch-state view or PS1 address reconstruction.

| Form | Lines / score | Size B |
| --- | ---: | ---: |
| Same-mode control | 103 / 3731 | 1216 / 1216 |
| Mask previous state first, then AND with XOR | 130 / 6536 | 1212 / 1216 |
| XOR AND (shifted bit AND previous state) | 119 / 4106 | 1212 / 1216 |
| Complement current state AND masked previous state | 123 / 5846 | 1212 / 1216 |

All miss. No pointer/view or constant-local device was introduced.

### st09 `func_801196C0` and `func_8011A09C`

Use a typed pointer to the tile's actual StgPos subobject for its three coordinate
reads, initialized in the matching-row arm before the allocation loop. Keep the
separate per-field node loads, including reloads after callbacks. Unlike the
earlier whole IdxRecord trial, node accesses retain their original spelling.
No dead position copy, pad, early one-use address or invariant recomputation was
added. A do-loop form joins failed allocation to the common counter increment.

| Function / form | Lines / score | Size B |
| --- | ---: | ---: |
| 196C0 same-mode control | 173 / 8722 | 880 / 924 |
| 196C0 position subobject | 165 / 9524 | 852 / 924 |
| 196C0 tile + row + table sum association | 165 / 9524 | 852 / 924 |
| 196C0 do-loop allocation form | 165 / 9524 | 852 / 924 |
| 1A09C same-mode control | 140 / 6502 | 892 / 932 |
| 1A09C position subobject | 155 / 6160 | 896 / 932 |
| 1A09C do-loop allocation form | 155 / 6160 | 896 / 932 |

All restored. The lower 1A09C score still has more differing lines and a size gap.

### main queue appenders

Duplicate the height store in the flag/probe arms, then separately try duplicating
their entire remaining tails (11-02 complete-arm ruling). Aliased record/queue/count
accesses keep their source order. No scalar-count workaround, barrier, volatile or
early one-use pointer was used.

| Function / form | Lines / score | Size B |
| --- | ---: | ---: |
| C794 same-mode control | 58 / 1995 | 304 / 312 |
| C794 height store in both arms | 24 / 920 | 312 / 312 |
| C794 entire queue tail in both arms | 49 / 2078 | 300 / 312 |
| C8CC same-mode control | 41 / 1808 | 320 / 324 |
| C8CC height store in both arms | 42 / 1753 | 336 / 324 |
| C8CC entire queue tail in both arms | 68 / 4737 | 424 / 324 |

C794 follow-up keeps its better height-arm form only in scratch. Replacing the
initial aggregate-to-halfword indexing with the actual `Shadow_queue[n].f0` field
ties 24 / 920, 312 B. An honest-size experimental count union (s32 value/u16[2])
also ties, with or without that field access; it does not eliminate the count
address register. It is not adopted and makes no alias-safety proof. Reusing the
neutral value local for f56 and, after its consumption, f16 gives 26 / 1115, 312 B
(11-02 disjoint-local-reuse rule). The best new draft still differs in height,
offset and count registers and count-address/load placement. All restored.

### main `Title_menu_tabs_draw`

Duplicate the complete fourth-tab link in each switch arm, including the default
that links the unfilled packet. Then duplicate the plate's link in its two arms.
This tests the 11-02 complete-arm ruling rather than repeating the previous CLUT
arithmetic, branch-sense and independent-store permutations.

| Form | Lines / score | Size B |
| --- | ---: | ---: |
| Same-mode control | 19 / 1085 | 1360 / 1364 |
| Tab link in all switch arms | 111 / 5655 | 1412 / 1364 |
| Also plate link in both arms | 115 / 6095 | 1420 / 1364 |

Both miss and are restored.

## Family boundaries

`tools/families.py --json` reports these exact normalized families. No form matched,
so no copy was ported. Only the explicitly named pool functions were trial-edited;
an outside-pool function in a pool file was not changed.

| Pool member | Other copies (all left alone) |
| --- | --- |
| st09 `func_801179AC` | st00:func_80111810, st0e:func_8010918C, st13:func_80105088, st14:func_801012CC, st1a:func_80124158, st1d:func_801109A4 |
| st09 `func_80118704` | st00:func_80112568 |
| st09 `func_80118DC0` | st00:func_80114170 |
| st09 `func_8011A09C` | st0e:func_8010D448, st13:func_80108B70, st14:func_80104B38, st1a:func_80125E80 |
| st1d `Stg_actor_reaction_begin` | st09/st0e/st13/st14:Stg_actor_reaction_begin, st1d:Stg_actor_reaction_begin_alt |
| st1d `func_8010E278` | st09:func_8010BED8, st0e:func_80103710, st14:func_8010A02C, st1d:Stg_chase_player_timed_b |
| st08 `func_80103ED0` | st03:Stg_wander_pick, st04:Stg_wander_pick, st05:Stg_wander_pick, st06:Stg_wander_pick, st0a:Stg_wander_pick, st0b:Stg_wander_pick, st0c:Stg_wander_pick, st0d:Stg_wander_pick, st0f:Stg_wander_pick, st10:Stg_wander_pick, st11:Stg_wander_pick, st12:Stg_wander_pick, st13:Stg_wander_pick, st19:Stg_wander_pick, st1a:Stg_wander_pick, st1b:Stg_wander_pick, st1c:Stg_wander_pick |
| st0e `func_80100BAC` | st14:func_8010E0B0 |

The other eight pool functions have no reported exact family, including the 924 B
spawn pass `func_801196C0`; similarity to the 932 B pass is not a family claim.

Questions: none. No unclear form is committed as MATCHING. Existing fixtures and
historical equivalence claims are unchanged; this pass claims only compilation
distance and final byte identity, not new FUNCTIONAL coverage.

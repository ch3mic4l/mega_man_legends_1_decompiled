# m7-stageasm37: master forms carried to lane4

Range base: `dd95f5ee8abed3cabf9ae8d10fd720fd4a44d97d` (required master merge).
All five copies retain their original `INCLUDE_ASM` arms. No compiler flags changed.
Figures are the first copied master form against the expected member, compiled with `--nonmatching`.
The linked ELF was initially stale, so these are conservative symbol-name comparisons, including local-helper relocation spelling.

| Function | Unit | Form | Lines off | C / expected | Remaining difference |
|---|---|---|---|---|---|
| `func_8010DF54` | st0e/switches_and_objects | FUNCTIONAL | 177 | 888 / 864 B | Defined low-half argument packing and memcpy entry reads differ in frame, instruction selection and allocation from the target's unwritten upper halves. Carried st14 `func_801059A8`; st0e table and line-helper identities remain local. |
| `func_8010E424` | st0e/switches_and_objects | FUNCTIONAL | 124 | 740 / 920 B | Typed draw-move packets and ordering-table links differ in scheduling, stack use and allocation. Carried st14 `func_80112868` with st0e scroll rows. |
| `Stg_actor_shadow_step` | st06/near_actors | FUNCTIONAL | 92 | 684 / 644 B | Complete actor view, memcpy transform snapshots and defined-width updates differ in allocation/scheduling. Carried st0a `Stg_actor_shadow_step`, preserving the existing exact `StgRec *` entry type. |
| `func_8010A924` | st19/proximity_actor_shots | FUNCTIONAL | 172 | 688 / 668 B | Defined wrapping arithmetic and full/low-half time intermediates change allocation and instruction choice. Carried st0a `func_80110AC4`. |
| `func_8010ABC0` | st19/proximity_actor_shots | FUNCTIONAL | 175 | 712 / 764 B | Defined wrapping packet arithmetic, signed row divisors and low-half radial coordinates change allocation and instruction choice. Carried st0a `func_80110D60`. |
| `func_80104A80` | st0e/ruins_actors | retry, original FUNCTIONAL retained | 7 | 168 / 180 B | A typed tint subrecord serves three stores; direct `f387` access removes the other early single-use raw address. The saved register, store base and restore sequence remain different (score 333). Required 30-minute farm permuter: `w4bq4okk` (task result in the report). The measured typed candidate is not committed; the original FUNCTIONAL body is retained unless a device-free match is validated. |
| `func_80113930` | st19/script_actors | retry, original FUNCTIONAL retained | 10 | 168 / 180 B | Forming the typed `+0x4e0` argument at its call removes D7. The frame, saved register and argument-address timing differ (score 529, including local helper relocation). Outside the eight-line permuter threshold; original body restored. |

The first five are outside the eight-line near-match threshold; no permuter run is warranted for those forms.
The prohibited st14 pair and st0e `func_8010E2D4` implementation were not changed.

## Family tests

The existing instruction-derived tests now execute the new members with their own data tables.
Each expected result is built from synthetic raw records, packet bytes, call traces and boundary cases.
No expected result is obtained by calling a sibling implementation.

| Test | Covered members after this task | Restored checks | Compiled hand mutant killed |
|---|---|---|---|
| `st14_func_801059A8` | st14 + st0e | 917 | st0e saturated brightness 16 to 15: 6 failed checks |
| `st14_func_80112868` | st14 + st0e | 601 | st0e direction predicate inverted: 30 failed checks |
| `st0a_Stg_actor_shadow_step` | st0a + st06 | 20,889 | st06 collision unconditionally enabled: 420 failed checks |
| `st0a_func_80110AC4` | st0a + st0b + st17 + st19 | 561 | st19 open upper time bound made inclusive: 18 failed checks |
| `st0a_func_80110D60` | st0a + st0b + st17 + st19 | 5,121 | st19 terminal active-count decrement made increment: 4 failed checks |

The actor test loops `f00` through 0, 1, 2 and 3 for **both** members, preserving the flags, state dispatch,
callback mutation, cooldown and below/equal/above speed-threshold coverage. Its st06 adapter calls the actual
`(StgRec *)` production signature; the dispatch fixture calls the exact `StgFn` signature.
All mutants were restored and every family test passed again.

## Members left for other lanes

- Spark family: st1a `func_80128F2C` (lane1; still ASM on merged master).
- Scroll family: st09 `func_801174E0` (lane3) and st11 `func_801090A8` (decomp).
- Actor tick: st05 `func_8010A9EC` (lane3; already FUNCTIONAL), st0c `func_80101E90`, st10 `Stg_actor_shadow_step`, st11 `func_801007CC` (decomp).
- Expanding ring: st0b `func_801102A4`, st17 `func_801114E4` were already FUNCTIONAL on master; unchanged.
- Fading ring: st0b `func_80110540`, st17 `func_80111780` were already FUNCTIONAL on master; unchanged.

`tools/dupes.py --list` and `family_apply.py --list` confirm the shared families; overlay-specific externs and
helper identities were mapped without converting foreign-lane members.

## Stretch inventory, smallest first

After the assigned copies, `next.py --segment st06|st0e|st19 --all` finds these remaining ASM primaries.
Each has a foreign-lane ASM sibling, so the same overlap guard excludes it. No eligible stretch function remains.

| Own member | Size | Guarded ASM member(s) |
|---|---|---|
| st0e `func_8010402C` | 200 B | st09 `func_8010C7F4` |
| st0e `func_801040F4` | 236 B | st09 `func_8010C8BC` |
| st0e `func_80103CDC` | 340 B | st09 `func_8010C4A4` |
| st06 `func_8011CFE8` | 420 B | st05 `func_801218A4`, st08 `func_8010A54C` |
| st06 `func_8011C890` | 456 B | st08 `func_80109DF4` |
| st06 `func_8011A59C` | 572 B | st08 `func_8010F6C4` |
| st06 `func_8011CBE4` | 720 B | st08 `func_8010A148` |

There are no remaining st19 ASM primaries in this inventory. `family_apply.py --list` confirms each guarded family.

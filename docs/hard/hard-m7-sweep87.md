# m7-sweep87 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`ea0e6124b`, `make check` green). `tools/pc/walk_farm.py` is still not on master, so the
candidates again came from the `INCLUDE_ASM` census (overlay functions up to 400 B, no identical copy in another overlay, not hard-logged, unclaimed).

Converted: see `git log ea0e6124b..HEAD`. Two forms worth knowing: a two-case `switch` compiles to a compare chain in case order, so where the target has the
jump-table tree an empty `case 2: break;` restores it (`func_8010C484`, `func_80124D94`; NEEDED comments in place); and a mask of `~2` held in a register
cannot be reached by `&= ~2` (sweep86 table).

## Back to / left as `INCLUDE_ASM`

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| `func_80117B0C` | st1a actor_chaser | score 5 | the target reads `lbu 8(a0)` through `a0`; the farm permuter found nothing better |
| `func_8010A7E4` | st17 orbit_actor | 2 lines, score 60 | one scheduling slot of a `goto found` search loop; the only permuter hit parks `0xFFFFFF` in a `new_var` (device) |
| `func_80118884` | st06 flyers_and_routes | score 1645 | target has `li v0,1` first and `lhu`; the farm permuter's best (640) needs three `new_var` temporaries (device) |
| `func_80101A40` | st18 text | 2 lines, score 400 | `lh` (target) against `lhu` at +0x1E and +0x26; the permuter's score-0 hit routes the reads through `new_var` pointer/int temps (device); casts and the `StgFx` view (`f1E`, `f26`) did not change the load |
| `func_801254E8` | st1a quad_actors_shutters | score 2025 | the target holds the two constants `0x3D4860A0`, `0x2E60BF` in `a1`/`a0` before the position loads and keeps the packet in `a2`; no plain store order gives that (a parked-constant device) |

Skipped without a try (a device or a sub-record shape that needs one): `func_8011C790` (`&rec->f440` taken early), `func_8011BD08` (spawner with the 0x440 sub-record),
`func_8010702C`.

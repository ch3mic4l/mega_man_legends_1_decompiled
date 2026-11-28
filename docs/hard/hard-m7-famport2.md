# m7-famport2 r2

The opening merge left six plain assembly functions in the owned overlays. Exact C twins are carried into this lane with their original assembly retained under `#else`. Overlay compiler flags remain `-G0`.

| Function | Form | Differing lines | Built / expected bytes | Difference |
| --- | --- | ---: | ---: | --- |
| st0c `func_80109974` | FUNCTIONAL | 81 | 504 / 424 | Correctly typed local vectors replace overlapping record views; code allocation and copy setup differ. The movement helper now accepts its actual `StgRec` record. |
| st0c `func_80101E90` | FUNCTIONAL | 92 | 684 / 644 | Typed actor access and byte-safe transform copies change register allocation; original state/collision/effect ordering is retained. |
| st10 `Stg_actor_shadow_step` | FUNCTIONAL | 92 | 684 / 644 | Same actor family, with this overlay's state table and damage helper. |
| st11 `func_801007CC` | FUNCTIONAL | 92 | 684 / 644 | Same actor family, with this overlay's state table and damage helper. |
| st11 `func_801090A8` | FUNCTIONAL | 124 | 740 / 920 | Typed scroll rows, double-buffer selection and GPU packet macros replace the assembly's scalar address/packet operations. |
| st0d `func_80108040` | FUNCTIONAL | 220 | 988 / 1064 | Camera-scene state machine uses copied vectors and argument words; original call order, signed halfword decisions and request publication are retained. |

The walker test checks 1,200 cases against a byte-image assembly model and call snapshots, including explicit below/equal/above cases at the `0x800` wrap threshold and `0x14` turn step. The st0c fixture checks both complete vectors passed to the bearing routine. Other overlays keep their existing fixture behavior.

The actor fixture checks five overlay copies with 195,609 checks. Its release cases cross zero/active timers with speeds `0x7fffff`, `0x800000`, `0x800001`, and `0x80000000` and release inhibition; they check the unsigned strict threshold and both timer decrements. Dispatch sets flag bit 0 in some cases, and the fixture checks the resulting state reset and damage-helper-before-dispatch order. Flags also exercise collision and effect calls. The scroll fixture checks three copies with 901 checks, including encoded GPU packets, both buffers and positive/negative phase wrap. The camera fixture runs 20,480 cases with 101,073 checks against a byte-offset assembly model, including separate turn responses, narrowing to signed halfword, all states and modes, sentinels, dialogue/fade waits and camera publication. Undefined camera stack residue is excluded.

Actual production mutants were built one at a time and rejected: changing the walk step from `0x14` to `0x15`; changing each new actor copy's strict release threshold to inclusive; changing the scroll phase mask from `0x3f` to `0x3e`; and testing the camera's full turn word instead of its low signed halfword. Restoring the sources makes all four focused fixtures pass again. Fixture-only helper wrappers fall through to the real functions outside their owning fixture.

No new function was within eight differing lines, so no near-match permuter was warranted. All six plain assembly functions present after the opening merge were reached; none remain in the assigned overlays. The foreign assembly member st09 `func_801174E0` of the scroll family was left to lane 3. Every foreign walker/actor twin in the merged checkout is already C. These do not block carrying already-C twins into this lane. Full farm validation is recorded in the task report for its exact tested SHA.

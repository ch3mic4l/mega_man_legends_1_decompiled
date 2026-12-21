# m7-stageasm26 r2: stage and shell overlays (lane 4)

Lines off and size compare the device-free C candidate with the PS1 assembly via `tools/diff.py --nonmatching`. FUNCTIONAL bodies retain the assembly in the PS1 build.

| Function | Unit | Lines off / built vs expected bytes | Result |
|---|---|---|---|
| `func_80108040` | st0d/`near_actors_and_awards` | 35, 1040 / 1064 | Time-boxed attempt; remains `INCLUDE_ASM`. A typed scene-argument/entry view and unsigned angle addition improved the prior 39-line form. The 30-minute farm permutation `ujq0e6z1` found no usable match: its lower-scoring candidate relied on an uninitialized pointer, a parked constant and a changed angle type. The scratch C has not been validated by an equivalence test and is not landed. |
| `func_800D8D08` | shl_0d/segmented_beam | 78, 804 / 776 | FUNCTIONAL with test; defined field and byte stores replace illegal cross-subobject accesses. Scratch permutations `ujtnuiqr` and `uk0kd6s0` found closer forms using invalid stores, rejected. |
| `func_80101DF8` | st15/epilogue | 6, 144 / 136 | FUNCTIONAL with test; split cross-field stores and removed parked constant. Farm `uliu3cl0`'s closer result changes call order and parks a constant; rejected. |
| `func_8010641C` | st03/near_actors | 39, 276 / 236 | FUNCTIONAL with test; defined position copies and wrapping turn. |
| `func_80113DB8` | st03/hoverers_tile_cubes | 31, 196 / 236 | FUNCTIONAL with test; actual data symbols and ordered resets. |
| `func_801003A0` | st15/epilogue | 20, 264 / 256 | FUNCTIONAL with test; removed parked constant and cross-field word alias. |
| `func_800D8988` | shl_0d/segmented_beam | 19, 212 / 228 | FUNCTIONAL with test; direct record field access. |
| `func_800D935C` | shl_05/landing_shot | 38, 220 / 244 | FUNCTIONAL with test; removed self-stores and defined wrapping. |
| `func_8010B6D0` | st03/forest_dialog_partner | 23, 292 / 268 | FUNCTIONAL with test; field stores and call order. |
| `func_801019EC` | st12/near_actor_modes | 53, 312 / 284 | FUNCTIONAL with test; typed matrices, real table extents. |
| `func_800D8D14` | shl_0b/timed_effect | 12, 328 / 336 | FUNCTIONAL with test; removed scheduling device and defined timer wrap. |
| `func_800D8AE4` | shl_04/follow_effect | 37, 352 / 352 | FUNCTIONAL with test; typed layouts and wrapping translations. |
| `func_800D8894` | shl_04/follow_effect | 12, 356 / 356 | FUNCTIONAL with test; typed object and removed frame padding. |
| `func_8010AA28` | st03/forest_script_dialog | 32, 352 / 356 | FUNCTIONAL with test; defined position copy and angle wrapping. |
| `func_8010885C` | st03/near_actors | 18, 352 / 364 | FUNCTIONAL with test; direct tail access. |
| `func_80101C4C` | st0f/area_spawns_and_near_actors | 18, 352 / 364 | FUNCTIONAL with test; same tail family. |
| `func_801027E0` | st12/near_actor_modes | 18, 352 / 364 | FUNCTIONAL with test; same tail family. |
| `func_801010C0` | st1c/museum | 18, 352 / 364 | FUNCTIONAL with test; same tail family. |
| `func_8010AB8C` | st03/forest_script_dialog | 27, 384 / 368 | FUNCTIONAL with test; defined distance and turn wrapping, correct symbol and position copy. |
| `func_80101F5C` | st10/area_spawns_and_near_actors | 55, 408 / 388 | FUNCTIONAL with test; byte copy and position copies avoid incompatible views. |
| `func_80103A74` | st0f/area_spawns_and_near_actors | 37, 452 / 436 | FUNCTIONAL with test; direct fields, wrapping turn and position copies. |
| `func_800D8A6C` | shl_06/spread_shot | 72, 580 / 448 | FUNCTIONAL with test; real table extents, copy and wrapping arithmetic. |
| `func_800D8A7C` | shl_03/trail_shot | 72, 624 / 496 | FUNCTIONAL with test; defined copies, impact array and call ordering. |
| `func_801134F4` | st03/hoverers_tile_cubes | 84, 600 / 500 | FUNCTIONAL with test; raw PS1 table address and defined packed output. |
| `func_800D8854` | shl_06/spread_shot | 56, 544 / 536 | FUNCTIONAL with test; removed pad and sequenced RNG before rereading the record. |
| `func_80108EC0` | st03/near_actors | 41, 532 / 552 | MATCHING (stagerule1 F18; was FUNCTIONAL with test); real wait-table address and direct fields. |
| `func_800D8928` | shl_05/landing_shot | 191, 848 / 616 | FUNCTIONAL with test; defined temporary views, real table address and wrapping. |
| `func_8010AFC0` | st03/forest_script_dialog | 65, 828 / 780 | FUNCTIONAL with test; removed frame pad, defined position copies and turn. |
| `func_800D8854` | shl_02/aimed_shot | 100, 1204 / 1016 | FUNCTIONAL with test; defined matrix and position copies, wrapped products and stores. |

# m7-retry16d: pool functions that stay FUNCTIONAL

Lane swfix (mml-coder5), base `4f0e468f8`, no master merge. All figures come from `tools/diff.py FUNC --unit UNIT --nonmatching` on the lane tree, measured on 2026-11-07.
Pool: the FUNCTIONAL functions of st0a, st11, st12, st0c, st04, st16, st15, st0f, st18, st1c, st01, st1b, the shl_* overlays and support. That is 142 functions, and none sits in a file that the decomp, farmhits, lane3, lane4 or lane6 branches change.
Each function was classified by its devicelint line and its comment, then checked against the 2026-11-01..04 rulings. Only forms that a ruling opened were tried.
None was promoted. A function's figure is "MATCH" when its kept device C matches.

## Groups closed by a ruling (no form tried)

| Group | Functions (size, lines with the kept C) | Ruling that closes it |
|---|---|---|
| D14 cast word store at +0x15C (69) | st15 `func_80100FF0` (116 B, 3), `func_80101524` (124, 3), `func_80101B94` (172, 1), `func_80101C40`, `func_801019D0`, `func_80101DF8` (MATCH); st04 `func_801051EC` (160, 2), `func_80106048` (160, 2), `func_80104BA8` (272, 2), `func_801054B0` (320, 4), `func_80107C24`, `func_80106568`, `func_801067A8` (MATCH); st0f `func_80103C28` (176, 2), `func_801043CC` (MATCH); st1b `func_80108AEC` (176, 9), `func_80108E2C` (176, 2), `func_80109748` (176, 9), `func_80106228`, `func_80106A54`, `func_80105108`, `func_8010603C`, `func_80104FE4`, `func_8010706C`, `func_80105408`, `func_80107334`, `func_801066F4` (MATCH); st0a `func_80102E8C` (204, 1), `func_80102F58` (208, 2), `func_80103098` (208, 2), `func_8010BCC0` (416, 5), `func_8010BECC` (468, 3), `func_80107700`, `func_8010B938`, `func_80104030`, `func_801038EC`, `func_801094F8`, `func_80101DF4`, `func_80107428`, `func_8010F774`, `func_8010F1F0` (MATCH); st12 `func_801045E4` (212, 2), `func_80105308` (MATCH); `Stg_near_actor_init` in st04/st0a/st0c/st0f/st11/st12/st1b/st1c (448, MATCH); st18 `func_801019CC`, `func_80101644`, `func_80100AE8`; st16 `func_8010163C`, `func_8010211C`, `func_80101B88`, `func_801010D4`, `func_801012A0`, `func_80101D24`; st01 `func_8010080C`; st0c `func_80105794`, `func_801088B8`, `func_80106478`, `func_80101D04`; st11 `func_801040D0`, `func_80104DB4`, `func_80100640`; st1c `func_80102E3C` (all MATCH) | The original writes +0x15C with one `sw`. Only a cast word store or the f15C union produces it, and the 11-04 rulings refused both. Two honest halfword stores give two `sh` (`hard-m7-retry15d.md`). |
| Carry temp / hoisted read (12) | st0a `func_8010DD20` (1092, 23); st0c `func_80101350`, shl_09 `func_800D942C`, `func_800D947C`, shl_03 `func_800D8C6C`, shl_0b `Shl_spawn_ending_effect`, shl_08 `func_800D8F0C`, st18 `func_80101A40`, st04 `func_8010967C`, st0a `func_80109364`, `Stg_rowtab_create`, st1b `func_8010C3EC` (MATCH) | The early plain read is carried over the stores with no call between them. 11-02 refused carrying a temp across a store, and 11-04 refused a hoisted plain read with no call between (device). The late read gives a different load order. |
| Countdowns / row pointer before `rand()` (6) | st04 `func_80102E34` (364, 5), st12 `func_801027E0` (364, 5), st11 `func_801022CC` (364, 14); st0a `func_801056F0`, st0f `func_80101C4C`, st1c `func_801010C0` (MATCH) | The one-use table pointer is formed before `rand()` and read once after it. Under D7 a single use stays a device (stagerule1, functd7). The 11-03 early-LOAD allowance covers a load, not an address held across a call. The integer row form misses (retry9c, famport3). |
| `Stg_entry_setup` (8: st0a/st0c/st0f/st15/st16/st18/st1c/st01) | 324..464 B, MATCH | 11-03: the F354 early pointer is refused (st17/st1d copies FUNCTIONAL). |
| 388 B halfword family | st0a `func_801029CC`, st0c `func_801028DC`, st11 `func_80101218` (388, 3 each) | An early sub-pointer serves one halfword. 11-03 refused splitting it into two byte-field tests, and the family is excluded (stagefam3, solsw67/70). |
| D12 identical arms | shl_0a `func_800D8A88` (352, MATCH) | 11-02 refused merged identical arms behind a side-effect-free condition. The merged form gives 9 lines and 348 vs 352 B. Its frame slot also comes from shl_06, a cross-overlay sibling, which 11-04 refused. |
| D4 const local | st0a `func_80111680` (264, 2) | 11-04 refused a const local without a loop. |

## Functions tried here

| Function | Unit | Before | Form tried | After | Why it misses |
|---|---|---|---|---|---|
| `func_80108EDC` | st1b/text_801079C0 | 4 lines (device C) | the early `u16 *t = (u16 *)&obj->f4E0` replaced by a direct `*(u16 *)obj->f4E0` read at each of the two tests | 12 lines, 324 / 332 B, score 449 | Without the held address, cc1 drops the saved register and re-forms the base. The original holds one field address across the calls for two reads of the same field, and 11-02 ruled that the same field twice is still D7. File restored. |
| `func_801D9388` | support/text | MATCH (device C) | read only | unchanged | Three devices remain: the parked `scale` set inside the loop (11-01 allows a const local only when it is set once before the loop), the selection read hoisted above the stores with no call between (11-04 device), and the `D_801DC212[0x44]` view. retry12b already logged the natural constants with the late read (37 lines, 388 B). |

## Already exhausted (no new ruling since their last round)

- 260 B x 4 (st0a `func_8010B444` 7, st0c `func_801083C4` 8, st11 `func_80106D00` 7): only the a0/s0 register choice is left. The farm permuter found nothing (families10, retry8b).
- st16 `func_80100A7C` (14): the closer forms need D4 plus an early player pointer (stageasm46/51). Byte flags with a late read regress to 28 lines and 164 B.
- support `func_801D8490` (8), shl_05 `func_800D935C` / st0a `func_80112638` (38), st12 `func_801019EC` (23), st11 `func_8010011C` (6), the 644 B family (st0a `func_80101F80`, st0c `func_80101E90`, st11 `func_801007CC`, 7 each), the 716 B family (st0a `func_8010B0A8` 22, st0c `func_80108028` 16, st11 `func_80106964` 16) and the other 54 "other" rows in the scratch census: each has five or more earlier rounds in `docs/hard*.md`, and none of their forms is reopened by a 11-01..04 ruling.

No farm permuter run was spent: no function came within reach under an allowed form.

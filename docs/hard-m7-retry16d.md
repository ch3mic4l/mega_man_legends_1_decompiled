# m7-retry16d: pool functions that stay FUNCTIONAL

Lane swfix (mml-coder5), base `4f0e468f8`, no master merge. All figures come from `tools/diff.py FUNC --unit UNIT --nonmatching` on the lane tree, measured on 2026-11-07.
Pool: the FUNCTIONAL functions of st0a, st11, st12, st0c, st04, st16, st15, st0f, st18, st1c, st01, st1b, the shl_* overlays and support. That is 142 functions, and none sits in a file that the decomp, farmhits, lane3, lane4 or lane6 branches change.
Each function was classified by its devicelint line and its comment, then checked against the 2026-11-01..04 rulings. Only forms that a ruling opened were tried.
None was promoted. A function's figure is "MATCH" when its kept device C matches.

## Groups closed by a ruling (no form tried)

| Group | Functions (size, lines with the kept C) | Ruling that closes it |
|---|---|---|
| D14 cast word store at +0x15C (69) | st15 `func_80100FF0` (116 B, 3), `func_80101524` (124, 3), `func_80101B94` (172, 1), `func_80101C40`, `func_801019D0`, `func_80101DF8` (MATCH); st04 `func_801051EC` (160, 2), `func_80106048` (160, 2), `func_80104BA8` (272, 2), `func_801054B0` (320, 4), `func_80107C24`, `func_80106568`, `func_801067A8` (MATCH); st0f `func_80103C28` (176, 2), `func_801043CC` (MATCH); st1b `func_80108AEC` (176, 9), `func_80108E2C` (176, 2), `func_80109748` (176, 9), `func_80106228`, `func_80106A54`, `func_80105108`, `func_8010603C`, `func_80104FE4`, `func_8010706C`, `func_80105408`, `func_80107334`, `func_801066F4` (MATCH); st0a `func_80102E8C` (204, 1), `func_80102F58` (208, 2), `func_80103098` (208, 2), `func_8010BCC0` (416, 5), `func_8010BECC` (468, 3), `func_80107700`, `func_8010B938`, `func_80104030`, `func_801038EC`, `func_801094F8`, `func_80101DF4`, `func_80107428`, `func_8010F774`, `func_8010F1F0` (MATCH); st12 `func_801045E4` (212, 2), `func_80105308` (MATCH); `Stg_near_actor_init` in st04/st0a/st0c/st0f/st11/st12/st1b/st1c (448, MATCH); st18 `func_801019CC`, `func_80101644`, `func_80100AE8`; st16 `func_8010163C`, `func_8010211C`, `func_80101B88`, `func_801010D4`, `func_801012A0`, `func_80101D24`; st01 `func_8010080C`; st0c `func_80105794`, `func_801088B8`, `func_80106478`, `func_80101D04`; st11 `func_801040D0`, `func_80104DB4`, `func_80100640`; st1c `func_80102E3C` (all MATCH) | The original writes +0x15C with one `sw`. Only a cast word store or the f15C union produces it, and the 11-04 rulings refused both. Two honest halfword stores give two `sh` (`hard-m7-retry15d.md`). **Result (m7-scalez1, 2026-11-08):** reopened by the 2026-11-07 ruling; all 69 MATCHING via `STG_SET_SCALEZ_COLOUR` (`include/ovl/stgrec.h`), none left FUNCTIONAL. |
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

- 260 B x 3 in the pool (st0a `func_8010B444` 7, st0c `func_801083C4` 8, st11 `func_80106D00` 7): only the a0/s0 register choice is left. The farm permuter found nothing (families10, retry8b).
- st16 `func_80100A7C` (14): the closer forms need D4 plus an early player pointer (stageasm46/51). Byte flags with a late read regress to 28 lines and 164 B.
- The 36 functions in the table below: each has earlier rounds in `docs/hard*.md`, and no 11-01..04 ruling reopens any of their forms. Line counts are only given where the earlier entry gives them.

| Unit | Function | Earlier entry (file, round) | Why no allowed form remains |
|---|---|---|---|
| support | `func_801D8490` (8) | `hard-m7-solsw70.md` (also swfix15, swfix18, leftover1, stageasm54) | OT base/index operand allocation. The inline, cursor, head/tail and argument-order forms were all tried before. |
| shl_05, st0a | `func_800D935C`, `func_80112638` (38) | `hard-m7-retry14c.md` (also stagefam4, solsw68) | A same-asm family. The plain form leaves 38 lines; the forms that get closer are D2 devices. |
| st12 | `func_801019EC` (23) | `hard-m7-solsw57.md` (also stagesingle2 r4/r5, solsw22, solsw52) | A private sp+0x10..0x1F frame gap. No single original sibling covers it (11-01 / 11-02 frame rules). |
| st11 | `func_8010011C` (6) | `hard-m7-retry13b.md` | A copy of `Stg_entry_setup`. The F354 early pointer was refused on 11-03. |
| st0a, st0c, st11 | 644 B family: `func_80101F80`, `func_80101E90`, `func_801007CC` (7 each) | `hard-m7-retry13b.md` | The `lhu; nop; addiu; sh` decrement is scheduled after the argument setup. The only score-0 form is the do{}while(0) duplicated if/else, a device (11-03). The store reorder (score 240) is not covered by the 11-01 rule and still does not match. |
| st0a, st0c, st11 | 716 B family: `func_8010B0A8` (22), `func_80108028` (16), `func_80106964` (16) | `hard-m7-solsw126.md` (also retry8b, retry13b) | The computed heading is held in a local before the call. Inlining it was tried, and no ruling allows the local. |
| shl_04 | `func_800D8AE4` | `hard-m7-retry13d.md` (also farmhits22, stageasm26, stageasm46) | The matrix sits at a different frame offset (0x60 against 0x48), and no sibling covers the frame pad (D5). |
| shl_05 | `func_800D8928` | `hard-m7-retry13d.md` (also devsweep1, farmhits22, stageasm46) | The flags byte at +0 is loaded and stored back unchanged. Only a self-assignment produces that, which is the D2 device. |
| shl_06 | `func_800D8854` | `hard-m7-solsw56.md`, `hard-m7-retry13d.md` | Register allocation and the order of the RNG call and the allocation. The scalar aim needs the 0x60 frame, and no sibling covers it. |
| shl_0d | `func_800D8988` | `hard-m7-solsw64.md` (also leftover1, solsw14, solsw27, solsw45) | The level pointer serves one field. A one-field pointer is refused, and the function has no second use. |
| shl_0d | `func_800D8D08` | `hard-m7-solsw64.md` | Reusing the dead local for the tail length was tried and still misses (58 lines, 768 / 776 B). |
| st04, st12 | 552 B family: `func_80103498`, `func_80102E44` | `hard-m7-solsw59.md`, `hard-m7-solsw62.md` (also solsw54, stagerule1, retry7c) | The wait-table address is held across opaque calls. That is still D7 / F354: 11-03 allows early loads only, not a held address. |
| st04 | `func_80107264` | `hard-m7-solsw60.md` (also stageasm21, stagesingle1, solsw13, solsw39) | Its fresh round misses: 66 lines on the control, 46 at best (744 / 744 B), with no further allowed change. |
| st0a, st0c, st11 | 316 B family: `func_8010AC9C`, `func_80107C1C`, `func_80106558` | `hard-m7-solsw126.md` (also smallasm2, stagefam3, retry13b) | The word clears over typed field pairs include +0x15C, a cast word store (D14, refused 11-04). The descriptor loads are also scheduled differently. |
| st0a, st0c, st11 | 456 B family: `func_8010B548`, `func_801084C8`, `func_80106E04` | `hard-m7-solsw126.md` (also famport4, retry13b, solsw54) | Register allocation for the angle mask, plus a sub-pointer held for one use (D7). No ruling makes a mask or frame exception. |
| st0a | `func_80110AC4`, `func_80110D60` (`text_8010F1F0` family) | `hard-m7-retry13d.md` (also stageasm44) | Register allocation, frame layout and packet-store scheduling differ across the whole family. |
| st0c, st12, st1b | 424 B family: `func_80109974`, `func_80106F28`, `func_8010A380` | `hard-m7-solsw126.md` (also retry13a, stageasm56, retry7c, solsw54) | Allocation around the route turn, the copy and the call. No original sibling in the same overlay covers the new frame gap. |
| st0f | `func_80103A74` | `hard-m7-retry13a.md` | A saved tail pointer with a single use is refused. There is no second distinct tail field and no qualifying typed pass. |
| st12, st1b | 472 B family: `func_80105DA0`, `func_80107DCC` | `hard-m7-retry13a.md` | A zero is kept in `s2` and added to the heading. That is the refused always-zero arithmetic device, and the function has no loop for the named-constant rule. |
| st15 | `func_801003A0` | `hard-m7-solsw5.md` (also lockmask1, retry10b, retry10c) | The only matching cast is the f38 union form, which was refused on 11-03. |
| support | `func_801D9C74` | `hard-m7-solsw70.md` (also stageasm54, leftover1, solsw12, solsw36, solsw53) | A large renderer that is sensitive to aliasing. The typed record, accessor and allocation forms were all tried before. |
| support | `func_801DA7DC` | `hard-m7-solsw70.md` | A renderer whose misses are register allocation and aliasing. An explicit quad, named constants, inline helpers and consumed-extent reuse were all tried. |

## Count

The pool has 142 unique functions: 100 in the groups closed by a ruling, 2 tried here, 4 in the first two exhausted entries and 36 in the table. No function sits in two groups. `Stg_near_actor_init` and `Stg_entry_setup` each count once per unit (8 units each). The st10 copy of the 260 B family is outside the pool. An earlier draft of this file spoke of "54 other" rows in the scratch census. That figure was wrong: 25 pool functions are named nowhere else in this file, and with the 11 named before them the table has 36.

No farm permuter run was spent: no function came within reach under an allowed form.

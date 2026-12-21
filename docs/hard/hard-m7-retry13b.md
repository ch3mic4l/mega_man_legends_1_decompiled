# m7-retry13b: lane 3 FUNCTIONAL retries in st11 and st10 under the 11-01..11-04 rulings

Lane 3, task m7-retry13b r1, base `1264a2088`. The pool was st11 `text.c` (`func_8010011C`, `func_801007CC`, `func_80101218`),
st11 `npcs_and_shooters.c` (`func_80106558`, `func_80106964`, `func_80106D00`, `func_80106E04`) and st10 `text.c` (`Stg_actor_shadow_step`,
`func_80101F5C`). Each function was checked against its logged device, and only forms that a 2026-11-01..04 ruling allows were
used. Family copies in free files were ported too (st0a, st0c, st06 `text_80107B94.c`; swfix's st06 `text_80106618.c` is busy
and has no copy here). Scores are `tools/diff.py --nonmatching` scores.

## Demoted in review (r1fix)

| Function | Form tried | Why FUNCTIONAL |
| --- | --- | --- |
| st11 `func_80106558` | st10 `func_80107940`'s form (m7-retry8b): byte-identical, but only with `*(u32 *)` word stores over halfword field pairs (+0x15C, +0x310, +0x31C, +0x328, `f320.vx`/`.vz`, +0x32C..+0x334) | Cast word stores over typed fields are refused (2026-11-04 retry10d and retry13c rulings). Back under `NON_MATCHING` with its earlier typed-field C (m7-retry13b-r1fix, review P1); not rematched. |

## Closer FUNCTIONAL

| Function | Before → after | What is left / question |
| --- | --- | --- |
| st11 `func_80106D00` | score 1045 → 35 | The byte loop is now PS1-layout word clears, as in st10 `func_801080E8`. What is left is the a0/s0 base of the tail stores after `move a0,s0`, already logged as unmatched (`hard-m7-retry8b.md`, 35 after a 30-minute farm permuter run). |
| st11 `func_80106964`, st0a `func_8010B0A8` | 9735 → 0 (st11), 9750 → 95 (st0a) | st10 `func_80107D4C`'s typed sub-record form. The PS1 code is byte-identical under `NON_MATCHING`, but only with the heading `r->f56 + r->f320.vy` in a temp set before the turn call (inlined: score 400). No ruling covers that temp, so both stay FUNCTIONAL (question, also asked in m7-retry8b). st0a's 95 is its own register allocation. |
| st11 `func_80106E04`, st0c `func_801084C8`, st0a `func_8010B548` | 5614 → 285, 4669 → 285, 6709 → 305 | st10 `func_801081EC`'s pitch-turn form (watched word as a PS1-layout `s32`, `u16` target and current). What is left: a 16-byte frame gap that no single sibling covers (refused, 11-02), and a single-use sub pointer (D7). |
| st10 `Stg_actor_shadow_step`, st11 `func_801007CC`, st0a `Stg_actor_shadow_step`, st0c `func_80101E90`, st06 `Stg_actor_shadow_step` (the 644 B actor tick) | 5230 → 285 each (7 lines, 640 vs 644 B) | st05 `func_8010A9EC`'s form: struct copies of the saved transform, a `P8` unit for the lwl/lwr position copy, PS1-layout sub-record reads. What is left is the `lhu; nop; addiu; sh` decrement that cc1 schedules after the argument setup, where the asm has it before (the `li` goes into the load delay slot). This is already logged as unmatched in `hard-ptrorder.md`, `hard-m7-swfix15.md` and `hard-m7-sweep100.md`. The only score-0 form is an if/else duplicated inside `do {} while (0)`: a device (11-03). A store reorder of the read-modify-write gives 240, which the 11-01 rule (independent stores) does not cover and which is still not a match. No farm permuter run: a permuter result would need one of the refused forms above. |

## Not tried (excluded)

| Function | Why |
| --- | --- |
| st11 `func_8010011C` | A copy of `Stg_entry_setup` (excluded in the brief; the F354 early pointer was refused 11-03). |
| st11 `func_80101218`, st10 `func_80101F5C` | Copies of the `func_8010B438` family (excluded in the brief; halfword split into two byte-field tests refused 11-03). |

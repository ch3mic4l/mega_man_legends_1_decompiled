# m7-singlerule1 r1: single-copy stage retries after the 2026-11-02 rulings

Range base: `d0ef2547638f08fd0c5f4cb43dfc794e017a5e4f`, the clean merge of master.
The merge passed `make check` and `make pc-check` before these retries.
Only non-excluded FUNCTIONAL rows of the stagesingle3/4 censuses are eligible.
Every row below is absent from the 1,096 families in a fresh `tools/families.py --json`
census (2+ copies). Protected functions and other overlays are not candidates.
No compiler flags, cuts, callee signatures or existing functests are changed.

## Ranked candidates

Figures are `tools/diff.py FUNC --nonmatching --unit UNIT` on the freshly linked
matching tree at the base; sizes are the original function sizes. A matching
FUNCTIONAL body with a device would still need the device removed before promotion.

| overlay | function | bytes | fresh lines (score) | blocker | ruling or retry angle |
|---|---|---|---|---|---|
| st17 | `func_8010A7E4` | 160 | 2 (60) | mask load / loop-init order | Within 8 lines; named constant rule applies to the original before-loop mask register; const/non-const comparison required. |
| st17 | `func_8010B7A4` | 452 | 2 (20) | point index / effect cursor init order | Within 8 lines; independent field reads and typed array cursors may be reordered. |
| st14 | `func_8010CDB0` | 1076 | 4 (20) | second interpolation product register | Within 8 lines; independent field-read order and fully consumed local reuse. |
| st1a | `func_801022DC` | 348 | 7 (395), C 344 B | table row/column addressing and packet setup | Within 8 lines; keep the real flat array bounds and callee prototypes. |
| st1a | `func_80122268` | 480 | 13 (205) | unused frame gap, 0x40 vs 0x18 | FUNCTIONAL: no one sibling covers the whole gap; the union of sibling slots is refused (user 2026-11-02). |
| st1a | `func_8012C1C0` | 104 | 17 (405) | reused unsigned cell temp formerly rejected | A local may hold the next axis after the first value is fully consumed. |
| st17 | `func_80118578` | 212 | 18 (105) | flags/mask registers; prior bool/byte reuse plus dead store | Fully consumed local reuse is allowed; the dead store remains refused. |
| st19 | `func_8010601C` | 540 | 25 (148) | player/sub-record saved-register swap | FUNCTIONAL: the prior exact hit invents an always-true array-address branch, a refused codegen device. Honest best: 25 (148). |

## Screened out

- st1a `func_8010693C`: fresh 11 lines (735), 140 vs 144 B; st1a `func_80105DD8`:
  13 (745), 148 vs 152 B. Their original census's 2-line figures precede removal
  of the mask helper. Neither has a newly allowed blocker; constants parked to
  clear flags outside a loop remain devices.
- st1d `func_8010D27C`: fresh 9 (45), exact size; the +0x348 pointer still has
  only the +8 word store after it is set. The +0x368 call precedes that set, and
  its real byte-pointer parameter does not establish a typed sub-record pass.
- st1d `func_8010CF78`: the write-only result array is not an unused frame gap;
  the stagesingle4 / stagefam8 records establish no shared sibling slot.
- Remaining non-excluded, distant rows have no recorded blocker covered by these
  rulings. st19 `func_80106238`, st17 `func_80111AB8` and `func_80115C24` were
  already retried in stagesingle3 r6; its fresh-ELF measurement warning applies.
- Every census row marked excluded remains excluded, including the tempting
  duplicated-arm st1a `func_80125628`: the brief explicitly forbids touching it.

## Retry results

- st1a `St1a_draw_screen_flash` (was `func_801022DC`): **MATCHING**, 7 lines (395), 344 B to MATCH, 348 B.
  After the RNG draw, a named global-table pointer is initialized once, followed
  by the row pointer. The original holds the table address in a0 from that point;
  no call intervenes before its sole use. `u8 *const` gives 6 (130), 348 B, with
  the comparison commented as required. The table remains one real flat byte
  array; column 7 is not an inner-array overrun. Required 30-minute farm run zzwm0zw7/j545 completed on chris-box (6 cores,
  197,772 iterations, 5,780 compile errors), base score 390, best 175. The best
  changes the real shade table to volatile char (device); other outputs include
  changed linking behavior, uninitialized reads and dead locals. All rejected;
  the retained MATCH is a hand candidate. The launch used the tool default
  --where any rather than the lane rule's --where nfs; no duplicate run was made.

- st17 `St17_apply_first_hit` (was `func_8010A7E4`): **MATCHING**, 2 lines (60) to MATCH, 160 B. A named
  `u32 hit_mask` is initialized once, at its declaration inside the entry test,
  ahead of the loop; the original keeps the mask in a0 there. It is never
  reassigned. `const` stays 2 lines (160 B); the non-const comparison is commented,
  as the named-constant ruling requires. This form satisfies that limited
  exception; it does not authorize other parked constants. No repeated farm search.

- st19 `St19_fire_muzzle` (was `func_8010601C`): **FUNCTIONAL**, honest best 25 lines (148), 540 B.
  Review r1 rejected the invented `if (actor->f180)` branch: f180 is an array,
  so its address is always true and the original asm has no such condition.
  The duplicated-arm ruling only covers branches the logic already has.
  Restored the single-body C under `NON_MATCHING` and the PS1 `INCLUDE_ASM`;
  kept its name, human comment and assembly-derived fixture. Removed the local
  `St19PieceMotion` view; the mover again takes the existing position and fixed
  coordinates with its real `s16 *` / `s32 *` parameter types. Shared-type array
  work on `StgMove` is outside this fix. No new permuter run.

Variant measurements use the configured compiler and the base's fresh
ELF address resolver; any retained change is remeasured through `tools/diff.py`
after rebuilding its ELF. Previously searched bodies do not get another farm run.

## Remaining ranked functions (singlerule1 r1)

All five keep their existing FUNCTIONAL bodies and fixtures. Figures below use the
same fresh ELF resolver as the step-0 measurements; scratch scores do not establish
a promotion, and no scratch body is retained.

| rank | overlay | function | retained lines (score) | attempts / remaining blocker |
|---|---|---|---|---|
| 1 | st17 | `func_8010B7A4` | 2 (20), 452 B | Index initialization before the loop and a while loop remain 2 (20); moving the second index first gives 5 (285). The point-index / effect-cursor initialization order still swaps. Existing honest-body farm searches suffice; no repeat. |
| 2 | st14 | `func_8010CDB0` | 4 (20), 1076 B | Independent product loads, reversed product operands, consumed product-local reuse, direction-first and sum-first forms: best 4 (20); direction/sum variants give 8-68 lines, some 1084 B. The second interpolation product still occupies the wrong register. Existing protected search is not repeated. |
| 3 | st1a | `func_80122268` | 13 (205), 480 B | The 40-byte unused local area is sp+0x10..0x37. Same-table sibling `func_80122448` has real objects at 0x10..0x27; `func_801226E4` has real objects at 0x18..0x37. Their union covers it, but no one sibling covers it all. The user ruling of 2026-11-02 refuses a union of sibling slots: one sibling must cover the whole gap. Remains FUNCTIONAL; no pad added. |
| 4 | st1a | `func_8012C1C0` | 17 (405), 104 B | Reusing one unsigned/signed cell local for the second axis after the first is consumed gives 18 (150), 104 B. Masked versions give 20 (355), 112 B. The lower scratch score adds a differing line; existing body kept. No repeat of yugfa766. |
| 5 | st17 | `func_80118578` | 18 (105), 212 B | Boolean-to-byte reuse after full consumption gives 18 (105), or 18 (95) at the third byte. State-byte reuse gives 21 (150). No line improvement; the readable existing byte cursor stays. No dead store or width device added, no repeat search. |

The frame evidence is from the original asm of the handler table `D_80133134`:
`func_80122448` uses a VECTOR at sp+0x10 and an SVECTOR-sized position at sp+0x20;
`func_801226E4` uses SVECTORs at sp+0x18 and sp+0x20 and a VECTOR at sp+0x28.
The latter is excluded and was inspected only as permitted sibling evidence.
Other same-table handlers have no local area covering sp+0x10..0x37.

Ruling received (user 2026-11-02): one sibling must cover the whole gap at
those same offsets. The union of `func_80122448` sp+0x10..0x27 and
`func_801226E4` sp+0x18..0x37 is refused. st1a `func_80122268` stays FUNCTIONAL;
this question is closed.

All eight ranked rows were reached; screened-out and excluded rows were not retried.

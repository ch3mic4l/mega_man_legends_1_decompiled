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
| st1a | `func_80122268` | 480 | 13 (205) | unused frame gap, 0x40 vs 0x18 | Original sibling asm can establish shared slots; no sibling has yet been established. |
| st1a | `func_8012C1C0` | 104 | 17 (405) | reused unsigned cell temp formerly rejected | A local may hold the next axis after the first value is fully consumed. |
| st17 | `func_80118578` | 212 | 18 (105) | flags/mask registers; prior bool/byte reuse plus dead store | Fully consumed local reuse is allowed; the dead store remains refused. |
| st19 | `func_8010601C` | 540 | 25 (148) | player/sub-record saved-register swap | Duplicated complete if/else bodies are allowed; the prior exact hit used that form. |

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
  array; column 7 is not an inner-array overrun. Required farm run zzwm0zw7/j545
  is still being collected; the retained MATCH is a hand candidate.

- st17 `St17_apply_first_hit` (was `func_8010A7E4`): **MATCHING**, 2 lines (60) to MATCH, 160 B. A named
  `u32 hit_mask` is initialized once, at its declaration inside the entry test,
  ahead of the loop; the original keeps the mask in a0 there. It is never
  reassigned. `const` stays 2 lines (160 B); the non-const comparison is commented,
  as the named-constant ruling requires. Prior comments treated every constant
  local as D4 and predate that exception. No repeated farm search.

- st19 `St19_fire_muzzle` (was `func_8010601C`): **MATCHING**, 25 lines (148) to MATCH, 540 B. The complete
  duplicated `f180` arms fix the saved-register swap. A local, layout-checked
  movement view supplies real arrays to `func_8002FFC4`, which indexes 3 elements.
  `make check` and the fully linked diff pass. The scratch FUNCTIONAL comparison
  reports 4 lines (20) from literal-address/relocation display; after linking
  plain C the diff is MATCH. No new permuter run: the old exact hit supplies the angle.

Variant measurements use the configured compiler and the base's fresh
ELF address resolver; any retained change is remeasured through `tools/diff.py`
after rebuilding its ELF. Previously searched bodies do not get another farm run.

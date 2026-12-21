# m7-macretry1: retries the four-field and computed-pair macros unblock

Task m7-macretry1 r1 (lane6), on top of m7-d16macros1 (`a4f61a5b1`), no master merge. Rulings used: user 2026-11-10 (four-field constant
macro; computed-pair macro, classes E and C-wide-computed; pair macros for class A2; no `u16` view at +0x34A). Measured with a full
`nice ninja` and `tools/diff.py` (`--nonmatching` for the forms that stay FUNCTIONAL).

## Promoted (MATCHING)

| Function | Unit | Size | Form |
|---|---|---|---|
| st06 `func_80115128` | leashed_scene_actors | 176 | `STG_SET_BYTE_QUAD` for the f08..f0B and f0C..f0F clears; `(u8)r->f0C` read |
| st06 `func_80110CFC` | charge_and_path_actors | 292 | `STG_SET_HALF_PAIR_WORD` for the +0x364 address over f364/f366; pair macros at +0x64, +0x330, +0x334, f354.x/y; `&r->f03` pass. The +0x36A/+0x36B/+0x36C byte stores keep the forms the MATCHING st0a/st0c/st10/st11 actors use |
| st03 `func_8010A788`, `func_8010C7E8`, `func_8010D268`, `func_8010DAE8` | forest_script_dialog, talk_npcs, forest_dialog_lead | | `STG_SET_BYTE_PAIR_HALF(sub.f2, sub.cnt, rand())` at +0x34A; `rec->sub` for the +0x348 view; `STG_SET_BYTE_PAIR` for state/f0B |

## Kept FUNCTIONAL or not tried

| Function | Unit | Size | Figures | Form tried, why |
|---|---|---|---|---|
| st09 `func_80105870` | ground_attacker | 356 | MATCH (device) | Not changed. The s16 store at +0x38C lies in `pad388` and only this function's asm shows a halfword there (st19 `func_80107724` writes a word at +0x38C, main `func_8003354C` bytes on another base), so the brief's two-function evidence for a new field is not met and `include/ovl/stgrec.h` is not changed. +0x384/+0x386 would be bytes (15 `sb` / 13 `sb` + 6 `lb` sites, also `sh`/`lhu` in st04/st0b), but without +0x38C the function stays FUNCTIONAL, so they were not added either. |
| st0a `func_8010B444` | woods_boss | 260 | 7 lines | The two word clears take `STG_SET_BYTE_QUAD` (no change in the diff); the a0/s0 tail stays: the f1C/f20/f24 stores and their loads go through a0 where the original uses s0. Tried: `if (f03 != 0) { f08 = 2; return; }` (12 lines, 256 B), uncast `vx << 16` shifts (7), a `SVECTOR *` to f180[2] (7). The farm permuter found nothing earlier (families10, retry8b). Kept FUNCTIONAL with its functest. |
| st10 `func_801080E8` | npcs_and_shooters | 260 | 8 lines | Same asm as st0a `func_8010B444` (normalised compare: identical). With `STG_SET_BYTE_QUAD` for the two word clears its current C (an inline `Stg_copy_position` memcpy) is 8 lines off: the same a0/s0 tail. Kept FUNCTIONAL with its functest. |
| st0a `func_80104030` | near_actors | 292 | 10 lines | With the pair macros (+0x44, +0x48, +0x64, +0x32C, +0x330, +0x364, state/f0B) and `STG_SET_HALF_PAIR_WORD` for the +0x368 address word, the `pos` copy to f35C..f362 (two lw/sw pairs in the original) stays four halfword stores: 10 differing lines. With the copy as two computed pairs from cast word reads of `pos` (refused 11-08, st0b `func_8011602C`): 15 lines, 276 B against 292. No honest typed word view of `pos` exists. Kept FUNCTIONAL with its functest. |
| st14 `Stg_actor_init` | interactive_and_patrol_actors | 300 | 24 lines | Its blocker is not only the word stores: with the four pair macros (+0x358 as f354.z/w, +0x35C, +0x368, +0x36C) and `STG_SET_HALF_PAIR_WORD` at +0x378, the diff stays at 24 lines (292 B against 300), the same as the cast form: the f158 store and the two `D_80098844` table reads are scheduled differently (best plain form 8 to 11 lines, `docs/hard/hard-m7-families3.md`). Kept FUNCTIONAL with its functest. |
| st13 `Stg_obj_init_child` | objects_and_actors | 308 | not tried | Its FUNCTIONAL reason is D7 (the `word_2c` pointer to f2C taken at the top and used after a call), not its +0x18 / +0x48 word stores; the macros do not lift it. |
| st09 `Stg_obj_init_links` | text | 328 | MATCH (device) | With the pair macros (+0x64, +0x44, +0x48, +0x32C, +0x330, state/f0B) and `STG_SET_HALF_PAIR_WORD` for the +0x368 and +0x36C address words it matches, but only with the cast word read that reloads +0x368 after the call (`PS1_P(u8, *(u32 *)((u8 *)obj + 0x368))[0xE]`): a cast word read needs a real field (11-03 retry10b, 11-09), and f368/f36A are two u16. Kept FUNCTIONAL. |
| st1d `Stg_obj_init_links` | text | 328 | 5 lines | The same macro form as st09 (and the same refused +0x368 word read) is 5 lines off. Kept FUNCTIONAL. |
| st0d `func_8010A670` | near_actors_and_awards | 216 | r2: 4 / 8 lines | Promoted in r1 (the r1 form matched), demoted in r2 (review finding 3): with the stores in the asm's order (f03 before f00; f09, f0B, +0x44, then f38.y) it is 220 B against 216 (8 lines); f03 before f00 alone with f38.y kept early is 4 lines. Back to FUNCTIONAL with its functest restored (see the r2 section). |
| shl_0a `func_800D8A88` | text | 352 | not tried | Its FUNCTIONAL reasons are the identical if/else arms (D12, refused 11-02) and an unused frame area whose sibling is in another overlay (refused 11-04); the two E word stores at +0x38/+0x3C are not its blocker. |

## Skipped (another branch changes the file or its functest)

- st13 `func_8010EFD4` (+0x34A, `objects_and_actors.c`): farmhits changes its functest `src/pc/functest/st13_func_8010EFD4.c`.
- st05 `func_8010A9EC` (+0x34A, `roamers_and_spawns.c`, farmhits), st09 `func_8010F8E8` (`ground_objects.c`, farmhits), st08 `func_801055A4`
  (+0x34A/+0x34C, `near_actors.c`, decomp).
- The `func_8010A670` family (pointer word at +0x44 over f44/f46, now the computed-pair macro): st04 `func_8010967C` (swfix), st05
  `func_8012916C` (lane3), st10 `func_8010D2AC` (farmhits), st19 `func_8010DDB4` (decomp). They follow st0d's verdict (r2: FUNCTIONAL, question open).
- The `func_8010B444` family twins st0c `func_801083C4` (decomp) and st11 `func_80106D00` (decomp): the same a0/s0 tail is expected.

## Notes

- st03 `func_8010A788`'s callee double `FTG_ST03_A788` (`src/pc/functest/wraps.c`, `wraps.h`, the st03 list in
  `tools/pc/configure_pc.py`) belongs to the dropped `func_8010A5D0` functest (324b56912), not to this function; no test uses it now.
  Left in place (a shared tools line); a cleanup can drop it with the other orphan wraps.

## r2 (review finding 3: st0d `func_8010A670` store order)

- Findings 1 and 2 (shl_09 `func_800D8F50`, st17 `func_8010F600`) are other lanes' (lane4 m7-rulretry1 demoted the shl_09 one; the st17
  one is queued for swfix, m7-matpad1). Their files were not touched.
- Measured with `nice ninja` and `tools/diff.py func_8010A670`:
  - asm store order (f03, f00, f02, f38, f09, f0B, +0x44, f38.y): 8 differing lines, 220 B against 216. The `rec->f38.y` load (`lhu` at
    0x8010A6C8, before the +0x09/+0x0B/+0x44 stores in the original) moves after the child stores, since `child` may alias `rec`.
  - f03 before f00 only, f38.y right after the f38 copy: 4 differing lines, 220 B. The original loads `rec->f00` before the f03 store
    (`lbu` at 0x8010A690); with the f03 store first the load cannot move above it.
  - the r1 order (f00, f03, f02, f38, f38.y, f09, f0B, +0x44): MATCH. In both places the asm loads from `rec` before an independent
    child store, which the compiler can only do when the C reads first: the store order in the asm looks like the scheduler's (load
    delay slot, call delay slot), not the source's.
- Tier: FUNCTIONAL (`#ifdef NON_MATCHING` + `INCLUDE_ASM`), body in the asm's store order as the brief asks; functest
  `st0d_Stg_award_a_part_spawn.c` and its registration restored byte for byte from `72f082bdc^` (340 checks; mutant `- 0x50` to `- 0x40`
  fails 20 of 340).
- Question: is the r1 order allowed under the 11-09 load-then-store ruling (a load the asm makes first, the store last)? If so the
  r1 form can be promoted again.
- The other six r1 promotions (st06 `func_80115128`, `func_80110CFC`; st03 `func_8010A788`, `func_8010C7E8`, `func_8010D268`,
  `func_8010DAE8`) were checked store by store against their asm: every store is in the asm's order. Not changed.

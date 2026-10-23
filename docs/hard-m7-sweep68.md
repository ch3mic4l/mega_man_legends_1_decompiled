# m7-sweep68 (decomp lane, r1): the farm's three HIT0s and the next overlay stops

(Continues `docs/hard.md`, as `docs/hard-m7-sweep67.md` does.) Six functions, all MATCHING (no FUNCTIONAL, no new functest).

| function | size | form |
|---|---|---|
| `st0b:Stg_effect_fade_step` (was `func_80114FB4`) | 148 B | the farm's HIT0. The colour word is stored as the bare code byte and read back inside the expression: `*(u32 *)(fx + 0x18) = 0x2E000000; *(u32 *)(fx + 0x18) = (level << 19) \| ((level << 11) \| *(u32 *)(fx + 0x18)) \| grey;`. The one-expression form `(((level << 11) \| 0x2E000000) \| (level << 19)) \| grey` swaps the two shifts (2 differing lines, the same size); every other operand order is 9 to 14 lines. `ticks` is `u32` (formlint) |
| `st13:Stg_area_dispatch` (was `func_80107D40`) | 96 B | the farm's HIT0, and an **unset local**: two identical calls under `if (unset) {...} else {...}`. The single call is 9 differing lines (100 B vs 96 B: the `sll` for `f0C * 10` lands after the table load and the delay slot holds a `nop`). A test of a parameter (`void f(StgRec *, s32 unused)`) also matches (rejected: it changes the signature the table calls it with); a test of the pointer, `arg0 == arg0`, or of `f09 < 0x100` does not. An earlier lane (`docs/hard-m7-farmhits1.md`) called this "no honest form" and left it `INCLUDE_ASM`; it is C now at the orchestrator's instruction, the comment at the site says what it is. Reading an unset local is undefined C: the arms are identical, so nothing depends on the value, and `make pc-check` is clean |
| `st13:Stg_state_tint_step` (was `func_8010DA34`) | 272 B | the farm's HIT0 body with the real `StgRec` fields; the three 5-bit channels go through three narrow locals first (the original loads all three bytes before the masks), `n` and `hold` stay narrow; every one of them carries its measured alternative |
| `st08:Stg_anim_start` (was `func_80111644`) | 156 B | the st0b copy's form with st08's tables; matched at once. The family has twelve MATCHING copies now |
| `st04:Stg_near_actor_step` (was `func_80102358`) | 444 B | the movement copies as in `func_80104CB8` (`StgMove`); the sub-record pointer is a local set at its declaration and used for both flag reads (reading the first flag through `arg0->sub.flags` is 12 differing lines); the last call is **two calls**, one per kind (1 or 3), not a ternary or a variable (5 differing lines, 440 B) |
| `st1b:Stg_entry_setup` (was `func_80100818`) | 520 B | the entry set-up in the family's form; the entry switch has case 1 **falling into** cases 0 and 2 (the player flag store is shared; the duplicated store is 15 differing lines, 532 B) |

Declarations: st04 now declares `func_80104AC4`, `func_8002C8CC`, `func_80032488`, `func_80051B68` and `func_80048E6C` once, above their first use (the later copies are gone); st08 moved `D_800AD168` and the `func_8011193C`/`func_800319F4` prototypes above `Stg_anim_start`.

## Names (`docs/naming.md`)
`Stg_effect_fade_step`, `Stg_area_dispatch`, `Stg_state_tint_step`, `Stg_near_actor_step` are new names; `Stg_anim_start` (twelfth copy) and `Stg_entry_setup` (22nd copy) joined their families. Identical-asm INCLUDE_ASM copies that take the new names when they are C: `st0e 0x8010D944` (`Stg_effect_fade_step`), `st09 0x8010BFE4` and `st0e 0x8010381C` (`Stg_state_tint_step`).

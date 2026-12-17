# hard.md continued: m7-swfix14

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix13.md` does.)

## m7-swfix14 (swfix lane, r1): overlay FUNCTIONAL -> MATCHING, the ones that did not match

Eleven overlay functions went from FUNCTIONAL to MATCHING in this task (the codegen notes are at each definition; the list and the times are in
the task's report). The functions below were tried and stay FUNCTIONAL, each with its functest. The idea carried over from m7-swfix13 was to
read the target's register allocation and scheduling as evidence of the source's shape (which values share a variable, which loads the source
wrote first).

### st00 `func_80112568` (372 B; the FUNCTIONAL C is 376 B, 37 differing lines with `--nonmatching` at the current tip): best 2 lines, needs a scalar view of the count

The door object's state 1 (the record's notes are at the definition and in `docs/hard-ptrorder.md`). Steps from the FUNCTIONAL C:

- `PS1_RESIDUE(v[3])` in place of `v[3] = 0` (the original never writes the upper half of the second stack word): same size, the same lines.
- **The count `Effect_sprite_queue_count` read and written as a scalar** through a second declaration, `extern s32 Effect_sprite_queue_count_n __asm__("Effect_sprite_queue_count");`
  (`stgmodel.h` declares it `s32 Effect_sprite_queue_count[]`, and through the array cc1 keeps the base address in a register): with it the function's head (both state tests,
  the list store) can match; r1 measured 22 -> 15 lines for this step alone.
- **One variable `x` for three values** (the m7-swfix13 lesson: the original carries the table byte ORed with 0x2E000000 and both stack
  words in the same register `v1`): `x = D_8011C918[t]; ... x |= 0x2E000000; p->w4 = x;`, then `x = *(u32 *)&v[0]; p->w8 = x;` and
  `x = *(u32 *)&v[2]; p->w10 = x;`: 14 lines (r2). Then `v[2] = 0x2BF0` written right after `p->w8 = x` (the decomp-permuter's idea, a
  10 min run from 960 to 190 that moved it lower; placed there by hand, the stores of +0xC and +0x14 kept in the FUNCTIONAL order):
  **2 differing lines**, same size. The tail of the block is then:

```c
        v[0] = 0x4F80;
        v[1] = -0x216;
        PS1_RESIDUE(v[3]);
        x = *(u32 *)&v[0];
        p->w8 = x;
        v[2] = 0x2BF0;
        p->w1C = 0xFFE0;
        p->w24 = 0xFFFF;
        p->wC = 0x3EC0E0E0;
        p->w14 = 0x25E0FF;
        p->w18 = 0x20;
        p->w20 = 0;
        x = *(u32 *)&v[2];
        p->w10 = x;
```

  The two lines left are one pair: the original stores the halfword `v[2]` before the word +8 (`sh` to sp+0x14, then `sw` to +8); cc1
  puts the `sw` first. `v[2]` before `p->w8 = x` is 14 lines; after `p->w1C` 17, after `p->wC` 12, later still 20 or more. (r2 note: the
  first attempt's variant file was lost with the scratchpad at the shutdown; this one was rebuilt in r2 and measured with
  `tools/diff.py func_80112568 --nonmatching`, which gives the same 2 lines.)
- Without the scalar view (the same C with `Effect_sprite_queue_count[0]`) it is 15 lines (score 530): the array base held in a register changes the head.

**Question (answered by the orchestrator, 2026-10-22): may MATCHING C use an asm-label scalar view of a global (`extern s32 X_view
__asm__("Effect_sprite_queue_count");`) when the shared header declares the global as an array?** No, not for now: the one precedent (`Shadow_queue_count_view`,
`src/main/game_8002C794.c`) is PC-side, and a second name for `Effect_sprite_queue_count` with another type is an aliasing hazard the PC build would carry
(the host compiler may assume the two names never alias). The function stays FUNCTIONAL; a later decision (for example `stgmodel.h`
declaring the count as a scalar for all its users) would reopen it.

### st00 `func_8010C6B8` (360 B; checked-in FUNCTIONAL 74 differing lines, 392 B): best variant 20 lines, 356 B

The sprite-id sequence step. Baseline (r3, `9b30b730`): the checked-in FUNCTIONAL C (with the null-cursor `seq_at` helper) measured with
the plain command `tools/diff.py func_8010C6B8 --unit st00/text_8010A9C8 --nonmatching` on the current built tree gives 74 differing
lines, 392 vs 360 B (score 5087). Without a current linked ELF (any source edit, even a no-op comment, makes `current_linked_elf` reject
the stale ELF, and the diff then compares symbols by name) the same C gives 69 lines (score 5047); the other `NON_MATCHING` block in the
file (`func_8010C35C`) changes neither figure. The 39 lines of the source comment are the first FUNCTIONAL form (`116c2e31`), before
`seq_at` (`85884ac8`). The best variant (not checked in) replaces the `seq_at` helper (the null-cursor fallback) with `PS1_P_LOW` /
`PS1_A_LOW` reads, keeps the counter's address in a pointer local (`cnt = &D_80122464`, as the original holds it in a register), writes the cursor's `+=`
through a `volatile u32 *cur` and computes `off = d * 4` before the test. What is left: the original moves the parameter to `s0` before it
saves `ra`, and it leaves a load-delay `nop` that our C fills (4 bytes). The permuter (20 min) went from 290 to 120 only through noise forms,
none of them a plausible source form.

### st00 `func_80117740`: still 2 lines

The note at the definition stands (the sign shift of `i / 12` is scheduled after the `andi` of the third `rand()` result). Six hand variants
of the `f1C` expression changed nothing. The permuter ran 7 minutes (stopped by the shutdown): best 15, the register difference the old note
gives.

### st05 `func_8012D61C`: still 20 lines

The `a1` / `a2` swap of `docs/hard.md` (`from` against `len`) stays. Nine variants (statement and declaration orders, the field reads
written inline, a plain rewrite: 39 lines) did not move it; the attempt started late and was stopped by the shutdown.

### support `func_801D81B0`: 9 lines; matches only with a scalar `u8` index (MATCHING since m7-swfix15 without it: the step byte through a pointer, `docs/hard/hard-m7-swfix15.md`)

It matches when the index byte `D_801DC208` is declared as a scalar `u8` (a second, scalar declaration of what the unit uses as
`D_801DC208[0]`). That was rejected for the same reason as the scalar count above: the PC build would carry two types for one object
(UBSan's object-size check and the host compiler's aliasing assumptions). Without it the best was 9 differing lines (11 in the note at the
definition and `docs/hard-ptrorder.md`: the step byte's address in `a1` and the increment before the constants in the original); that
form was in the session scratchpad, lost with the machine's shutdown. Stays FUNCTIONAL; the scalar index stays rejected (orchestrator,
2026-10-22).

### Not tried

- st00 `func_80111718`: its jump table is in the overlay's head data (not this task's: no splat change). MATCHING since m7-swfix16 (the table is the object's .rodata since m7-ovljtbl; docs/hard/hard-m7-swfix16.md).
- st03 `func_8010D400`: stays the question `docs/hard/hard-m7-swfix13.md` records (a split needs a splat/linker decision).

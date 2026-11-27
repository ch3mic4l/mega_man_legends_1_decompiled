# m7-mainsecond4: main FUNCTIONALs that stay FUNCTIONAL (lane 4, r1)

Figures are in-place measurements (the `#ifdef NON_MATCHING` guard dropped or the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored). Size cells are the `function size: built N bytes, expected M bytes` line of `tools/diff.py`.
Earlier rows are in `docs/hard/hard-m7-swfix20.md`, `docs/hard-ptrorder.md` and `docs/hard.md`.

| Function (unit) | Size built / expected | Best figure now | Variants tried this round | Why it stays FUNCTIONAL / ASM |
|---|---|---|---|---|
| `func_8001A968` (`game_80017618.c`) | 288 / 292 B | 40 lines, score 1525 (committed form) | a2 36 lines (1390), a1 42, b1 41, b2 39, b3 40, b4 42 | no variant under 36 lines; swfix20 reached 29 lines only with a device |
| `func_8002C8CC` (`game_8002C794.c`, -G0) | 320 / 324 B | 41 lines, score 1808 (committed form) | s2 31 (1048), s6 31, s7 31, s1 43, s3 47, s5 48 | the 31-line forms still differ in the register allocation of the loop; earlier rows: 24 (scalar), 38 (struct view) |
| `func_80035724` (`game_8003545C.c`) | 432 / 452 B | 17 lines (committed form) | g1 24, g2 19 (440 B, 875), g3 19, g4 17, h1 17, h2 24, h3 17 | the 0x38 frame needs an unused pad local `sp10[4]`, a device, so a match would not be MATCHING anyway |
| `func_80033F04` (`actor_anim.c`) | 780 / 696 B | 108 lines, score 3563 | field forms as in `docs/hard-ptrorder.md` | the near-match single-member-struct form (40 lines, permuter 180) is a device; the rest is the `sym+offset` on an absolute `.extern`: the maspsx patch keeps it, `gp_rel` is not chosen (`docs/compiler.md`, an assumption without an ASPSX fixture) |
| `func_8001E550` (`game_8001DDE4.c`) | 364 / 368 B | 63 lines, score 2503 | read of a never-assigned local (`a[3]`) | the asm reads an uninitialised stack word: UB, FUNCTIONAL by the 2026-10-23 ruling |
| `Cd_enqueue_4_id` (`game_80017618.c`) | 188 / 188 B (word form) | word-access form is byte-identical (the 11 lines the diff prints are `%hi` renderings only) | field forms: 37-38 lines, 180-184 B, scores 1765-2175 | the identical form views the request node and `CD_CUR()` as raw words (`(u32 *)`, `(u8 *)CD_CUR() + 8`), a fake view; the field form does not match |
| `func_8001CC7C` (`game_80017618.c`) | 232 / 228 B (earlier) | 22 lines, score 1248; 7 lines under `-fno-expensive-optimizations` (not adopted); permuter 120/330 | none new | INCLUDE_ASM |

## goto-retry tries (the func_80064A7C finding)

The form (a `goto retry` loop leaves no loop notes, so cc1 does not hoist constants into saved registers) applies only where the asm has a
real backward branch. `Cd_enqueue_4_id` (47 instructions) and `func_8001CC7C` (60 instructions) have **no branch instruction at all**
(`grep` of `b*`/`j` mnemonics over their asm: 0 hits), so the form is not applicable to either and nothing was tried. `func_80012C80` has
backward-looking `goto next` in the source, but the asm branch is a forward jump to the loop step, so it was matched without a retry form
(commit `dcda300d1`).

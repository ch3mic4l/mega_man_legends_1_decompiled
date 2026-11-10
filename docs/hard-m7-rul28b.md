# m7-rul28b r1: the user's 2026-11-10 rulings (questions 22, 25, 27) applied (lane4)

Base `3d495d31d` (no master merge). Figures from `tools/diff.py FUNC [--nonmatching] --unit UNIT` on the configured overlay pipeline.

## Q22: st06 `text_8011335C.c` + `text_80113EA0.c`: no merge (a real file boundary)

| measure | text_8011335C | text_80113EA0 | merged trial (both files concatenated, the unit's own cc1/maspsx/as) |
| --- | --- | --- | --- |
| .text | 0xB44 B at 0x1335C; the last function `func_80113DE4` (188 B) ends at 0x80113EA0 | 0x408 B at 0x13EA0 | 0xF4C B (= 0xB44 + 0x408, no text padding) |
| .rodata (one 5-entry jump table each) | 0x14 B at 0x801003D0 | 0x14 B at 0x801003E4 | 0x2C B: cc1 emits `.align 3` before each table, so the second table moves to +0x18 (4 B of padding at +0x14) |
| -G / compiler | overlay -O2 -G0 | the same | the same |

The original has no padding between the two tables (the second at 0x801003E4, 4 mod 8). In one object cc1 would align it to 8
(0x801003E8) and shift the rest of st06's rodata by 4 B: not byte-identical. This is the boundary rule `tools/gen_ovl_yaml.py`
split on (66e35c16b: a new object at the table of each address parity). So the files stay separate, and the functions that waited
for a same-file frame sibling across them (st06 `func_80113DE4` in text_8011335C, `func_801141EC` in text_80113EA0) stay
FUNCTIONAL; both also keep their D14 casts at +0x15C (hard-m7-scalez3c, hard-m7-solsw128).

## Q25: named self-store of the flags byte at +0

`STG_REWRITE_FLAGS(field)` in `include/stgpos.h`, beside `STG_REWRITE_HALF`, limited by its comment to the three functions of the ruling.

| function | before | with the macro | result |
| --- | --- | --- | --- |
| shl_05 `func_800D8928` (now `Shl05_initialize_shot`) | 15 lines, 608 / 616 B | MATCH (`STG_REWRITE_FLAGS(shot->f00);` after `Nearobj_mask_clear`) | r1 MATCHING; **r2 back to FUNCTIONAL** (the +0xC8 cast store, below), functest restored |
| st05 `func_80110214` | 12 lines, 296 / 304 B (plain); 0 only with the refused `countdown++; countdown--;` pair | 14 lines, 312 / 304 B | FUNCTIONAL, unchanged |
| st17 `func_8010B7A4` | 2 lines, score 20 (j / cursor init order) | 6 lines, 460 / 452 B (before the second loop) | FUNCTIONAL, unchanged |

The st05 and st17 targets have no load or store-back of +0 at all (st05 touches no +0; st17's only +0 access is `sb $s5, 0($a3)`,
the `fx->kind = 5` store into a new record). Their blocker is the cancelling increment pair (D2, hard-m7-devsweep1), which the
functriage1 census filed under "self-store". The macro only adds an `lbu`/`sb` pair their asm lacks, so the ruling opens no form for them.

## Q27: named NULL guard

`PS1_LOW_IF_NULL(T, p)` in `include/ps1ptr.h` (`p != NULL ? p : PS1_P_LOW(T, 0)`; one definition for both builds), applied at both
st19 sites (func_8010556C's guard was `PS1_KUSEG_P(StgRec, 0)`, the same host address). PS1 codegen unchanged; both functests pass
(`pc_functest --only`: 3,121 and 946 checks).

| function | figures (unchanged) | other blockers | result |
| --- | --- | --- | --- |
| st19 `St19_fire_muzzle` | 25 lines, score 148, 540 / 540 B | the s3/s4 swap of the player and shot-work pointers (hard-m7-retry20a), byte-offset casts on the raw shot-work pointer | FUNCTIONAL |
| st19 `func_8010556C` | 8 lines, score 40: all eight are relocation display (`lui 0x8011` / `%hi(D_80117ACC)`, `D_80098844`), the instructions are equal | master devicelint D16 at +0x64 (a word over `f64`/`f66`); `sub + 0x34` a word over `f31C`/`f31E`; the byte store at +0x73 inside `s32 f70` (waits for the Q28 f70 change); the word clear at +0x74 over `f74` and the pad (waits for the Q26 +0x70..+0x77 byte fields, lane6's rul28a) | FUNCTIONAL |

Found work: once rul28a (+0x70..+0x77 byte fields) and the Q28 f70 change are merged, `func_8010556C` may become MATCHING with
the pair macros at +0x64 and +0x31C and the four-field macro at +0x74 (its instructions already match).

## r2: `Shl05_initialize_shot` back to FUNCTIONAL until the +0xC8 conversion

The retry26c r1 review (finding 1) found that the r1 MATCHING form keeps `*(u32 *)((u8 *)shot + 0xC8) = 0;`, a hand-written cast
store across `StgRec` padC8/fCA/padCB (refused 11-08; Q25 covers only the flags self-store). The asm's single `sw $zero, 0xC8($s1)`
shows the width but does not make the form honest. The function is FUNCTIONAL again (`#ifdef NON_MATCHING` + `INCLUDE_ASM`, the
same C with `STG_REWRITE_FLAGS`, the name kept), and its functest is back as `shl_05_Shl05_initialize_shot` (the r1-deleted fixture,
renamed).

It matches (the r1 figures: 0 lines) once that store has an honest form: the planned +0xC8 conversion, split fields
`s16 fC8; u8 fCA; u8 fCB;` plus a word-clear macro, which lane6 owns (after lane6's merge, `.team/orch/hitmask1-report.md`).
When that lands, a re-promotion should also check the whole-record views the function writes through (`StgDisp` stores at
+0x90..+0x98 and `Shl05Motion` at +0x14..+0x43): the review did not flag them, but they are casts of `shot` to another record type.

Other rul28b sites checked: the r1 diffs add no other cast store. `STG_REWRITE_FLAGS` and `PS1_LOW_IF_NULL` are the only new
forms; the two st19 sites read through `PS1_LOW_IF_NULL` (no store), and both functions stay FUNCTIONAL.

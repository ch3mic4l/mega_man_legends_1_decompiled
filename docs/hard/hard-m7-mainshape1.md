# m7-mainshape1 r1: shapes from tailtool1's closer cells for three main FUNCTIONAL functions (decomp)

Task: tailtool1's ranked promotion trials (`docs/hard/hard-m7-tailtool1.md`, ranks 3-5) put another compiler cell
closer than the project compiler for `Start_pair_digits_draw` (Ca/0u), `Screen_curtain_draw` (Ca/0u) and
`Score_records_init` (Da/32u). The project compiler stays (gate D1); a cell's output is only a shape to copy into plain C.

Method: the clsring1 method (`docs/hard/hard-m7-clsring1.md`). One harness job per batch writes each form over the
function's `#ifdef NON_MATCHING` body, runs `tools/diff.py FUNC --nonmatching --unit UNIT --by-name` under the project
compiler and, where asked, under the cell (cc1/aspsx/-G/char swapped in `m2ctx.unit_compiler`), then restores the file.
Counts below are that tool's `differing lines` (tailtool1's matrix counts differ: 61/82/97 there are 53/74/72 here for the
same bodies).

## MJS jobs

| Batch | MJS ID | What |
|---|---|---|
| 1 | 261216-155319-e76663 | first batch; every diff failed: `expected/` objects not built in the job (fixed: the batch runs `ninja expected`) |
| 2 | 261216-155915-efd3fd | base bodies under project + cell; first hand forms (SPD cpl, SRI asg) |
| 3 | 261216-160908-cb36ac | SRI s1-s6, SPD t1-t3 (structured loops), SCD struct/scalar externs |
| 4 | 261216-163008-d08b00 | SRI v1-v5 (base-pointer forms), SCD u16[] gap, SPD g1/g2 (goto loop) |
| 5 | 261216-164823-270c22 | SPD d1-d7 (loop forms), SCD extern-shape forms |
| perm | 261216-164829-6d4357 | permuter preparation, Score_records_init (committed asg body) |
| 7 | 261216-172906-362444 | SRI p1-p4 (permuter run 1 reduced), SCD x1-x4 (gap reads split / volatile / indexed) |
| perm | 261216-172920-5471a8 | SRI permuter run 2 (search, seed: run 1's output-80) |
| perm | 261216-172932-333d86 | SPD permuter run 1 (search, seed: g3) |
| perm | 261216-175202-75efa5 / 261216-181309-5953e7 | SCD permuter run 1 (preparation / search, committed x4 body) |
| diff | 261216-181358-2c1d92 | committed x4 body at 8dfd9b8bac: `tools/diff.py Screen_curtain_draw --nonmatching --by-name`: MATCH |
| tip | 261216-185512-ce889b / 261216-192214-93a14d | tip gate at d218de0af5 (red: extentlint on the scalar `D_80098934`; functest-san abort in Screen_curtain_draw) |
| commit | 261216-205955-d20322 | commit gate of 612c3b3612 (Screen_curtain_draw back to BASE's body) |

## Score_records_init (src/main/game_80064060.c): 72 -> 22 lines, exact size (landed)

| Form | Project | Da/32u | Size |
|---|---|---|---|
| base (mainretry4 body: Pair view at +4) | 72 | 70 | 372 / 376 of 396 |
| **asg**: `pb = &D[i].b; pc = &D[i].c` set first, the stores through them; second loop `qc = &D[12 + i].c` too | **22** | 23 | **396** |
| s1, s2, s5, s6 (asg + a `Rec16 *r9` base or store reorders) | 47 | 48 | 396 |
| s3 / s4 | 77 / 60 | 77 / 61 | 392 / 380 |
| v1, v3 (`base9 = &D[9].b`, record 12 + i's b word through it) | 47 | - | 396 |
| v2 / v4 / v5 | 62 / 49 / 50 | - | 392 |

The Da/32u cell is no closer once the body has the right shape (23 vs 22). asg's 22 lines: about half are only relocation
names (`D_800C1B98` vs `Score_records+4`, same bytes). The real difference is one store: the original keeps
`&Score_records[9].b` (0x800C1C28) in `t6` across the second loop (the start of the three stepped pointers) and writes record
12 + i's `b` word to `t6 + 0x30 + i * 16`; the project compiler writes it as `%lo(Score_records + 0xC4)(at)` like the other
indexed stores, so `t6` becomes `v0`. Every form that names that base (v1-v5, s1-s6) lets loop.c reduce the store to a
fourth stepped pointer instead (47+).

The asg body replaced the mainretry4 body (commit `[main] Score_records_init: FUNCTIONAL body 75 -> 22`); locals keep
the old names `pair`/`tail` for the keepname hook, renamed in the naming pass if any.

Permuter run 1 (preparation `261216-164829-6d4357`, search `261216-165456-b090fb`, 30 min, 4 cores, committed asg body):
base score 395 -> 80 (`output-80-1`): `pc` declared before `pair`, `tail` dropped (record 12 + i's `c` stored directly),
`Score_records[i].zero = 0 ^ 0`. Reduced to plain C in batch 7: p1 (only the declaration order) 22, p2 (`tail` dropped too) 62, p3 / p4 (p2 with the old
declaration order / with `0 ^ 0`) 62. The permuter's 80 needs `tail` dropped together with its other edits; none of the plain
reductions beats the committed 22.

Permuter run 2 (search `261216-172920-5471a8`, 30 min, seeded with run 1's output-80): best 80 again (`output-80-1`,
`output-80-2`), nothing past run 1. The committed asg body (22 lines) stays.

## Screen_curtain_draw (src/main/game_800155A4.c): 74 -> byte-identical form found; not landed (refused view [P5], tip gate red)

| Form | Project | Ca/0u | Size |
|---|---|---|---|
| base (field-by-field stores, `prim_addr + 0x28`) | 74 | 78 | 328 / 320 of 324 |
| struct_scalar (`CurtainBar` 0x28-byte union, `bar++`, setXY4/setRGB0 macros, gap as a struct global, scalar `D_80098934`) | **36** | 51 | 324 |
| struct_arr (the same with `D_80098934[]`) | 47 | 54 | 332 / 324 |
| plain_scalar (gap as the plain `u16` global) | 53 | 73 | 300 / 308 |
| arrgap / s4s / s6s / s64s (gap through other extern shapes, scalar `D_80098934`) | 36 | - | 324 |
| s4a / s6a / s64a (the same, `D_80098934[]`) | 47 | - | 332 |
| vols / vola (gap `volatile`) | 48 / 72 | - | 324 / 332 |
| **w1**: gap as `((u16 *)&D_800C1B10)[4]` (Game_work's halfword 4), scalar `D_80098934` | **36** | - | **324** |
| w2 / w3 (gap through `D_800C1B10.w8` / a byte offset) | 66 / 66 | - | 308 |
| x1 / x2 (w1 for one bar, the plain `u16` global for the other) | 33 / 40 | - | 312 |
| x3 (w1 with the halfword `volatile`) | 36 | - | 324 |
| **x4**: w1 with the index a local, `s32 gap_index = 4`, `((u16 *)&D_800C1B10)[gap_index]` | **8** | - | **324** |

The Ca/0u cell is worse once the body has the right shape. The scalar `D_80098934` is what brings the exact size: with the
`[]` extern the compiler keeps the buffer address in a register across the first AddPrim. w1 landed (no new symbol, no new
absolute extern: the file is -G0). Its 36 lines: the compiler keeps the gap's address (`lui/addiu` of 0x800C1B18) in a sixth
saved register, where the original reloads it by `lui/lhu` before each of its four uses; the rest is the register shift that
follows (s5 for s4, a 0x30 frame for 0x28). The plain `u16` global avoids the address register but lets the compiler reuse the
loaded value (300 bytes, four loads fewer).

x4 (batch 7) landed next: with the index a local the address is no longer a constant cse can keep in a register, so each
of the four reads is rebuilt as the original's `lui/lhu` and the saved-register shift goes (36 -> 8 lines, exact size).

The x4 count of 8 is the harness's relocation-name lines only (`D_800C1B10+8` against the original's `Screen_curtain_gap`, the same
bytes): `tools/diff.py` on the committed body (MJS 261216-181358-2c1d92, rev 8dfd9b8bac) reports **MATCH**. Permuter run 1 on x4
(search 261216-181309-5953e7, 30 min) stayed at its base score 40 (those same relocation names), so no second run was spent.

Not promoted: the body is byte-identical only through `((u16 *)&D_800C1B10)[gap_index]`, a hand cast view of Game_work (`GameRec`
holds a `u32 w8` there), which [P4]/[P5] keep FUNCTIONAL (an `incompatible-view` written by hand), and `gap_index` is a
parked constant that only steers cse. No registered ps1-split macro covers a halfword read of Game_work, and the PS1-exact tier
([P21]) is a five-function pilot with no rollout without the user, so the function stays FUNCTIONAL (question in the task report).

### Taken back out (resumed r1, tip gate)

The tip gate at d218de0af5 (MJS 261216-185512-ce889b; functest half 261216-192214-93a14d) failed on this body twice:
the sanitizer pc_functest aborted (`ps1_from_host: host pointer ... is not inside ps1ram`: the final `PS1_A(bar)` is one past
the second packet, which the fixture places at the end of RAM; the base body advanced the PS1 address as a `u32`), and
extentlint flagged `Game_over_draw`'s `&D_80098934` once the file's declaration became a scalar. Since the form stays
FUNCTIONAL in any case ([P5] hand cast view), the base body and the `[]` declaration came back (commit 612c3b3612); the x4
form is kept here for a PS1-exact decision (see the task report's QUESTION). It would need, to land: the final store as
`prim_addr + 0x50` on a kept `u32` (to check: same bytes), and an extentlint/xdecl exception for the scalar `D_80098934` in this
-G0 file (the -G0 files game_80013FB8.c and game_80014394.c have one in xdeclcheck already).

x4, byte-identical under the project compiler (`tools/diff.py Screen_curtain_draw --nonmatching`: MATCH, MJS
261216-181358-2c1d92), with the file's `extern u32 D_80098934;` scalar (and `D_80098934` for `D_80098934[0]` in its two other users):

```c
#define CURTAIN_GAP (((u16 *)&D_800C1B10)[gap_index]) /* PS1-layout */
typedef union { POLY_F4 f4; u8 size[0x28]; } CurtainBar; /* a flat quad in a 0x28-byte packet slot */
PS1_LAYOUT(CurtainBar, 0x28);

void Screen_curtain_draw(void) {
    CurtainBar *bar;
    s32 gap_index = 4;

    bar = PS1_P(CurtainBar, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, 0, 0x140, 0, 0, 0x78 - CURTAIN_GAP, 0x140, 0x78 - CURTAIN_GAP);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, D_80098934)->ot1, bar++);
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, CURTAIN_GAP + 0x77, 0x140, CURTAIN_GAP + 0x77, 0, 0xF0, 0x140, 0xF0);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, D_80098934)->ot1, bar++);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(bar);
}
#undef CURTAIN_GAP
```


## Start_pair_digits_draw (src/main/game_8005ECE0.c): 53 -> 38 lines, not at the exact size (not landed)

| Form | Project | Ca/0u | Size |
|---|---|---|---|
| base | 53 | 59 | 248 of 236 |
| cpl / cpl_or / t1-t3 / d1-d7 (structured `for`/`while`/`do` loops) | 64-67 | 65-67 | 252 |
| g1 / g2 (one `goto` loop, flags tested in the condition) | 43 | 43 | 248 |
| **g3** / g7 (goto loop, the two flag bits read once before it) | **38** | - | 244 |
| g8 (the flag bits read after the `i < 0` test) | 39 | - | 244 |
| g4 / g5 / g6 (g3 as `do`/`for(;;)`) | 67-68 | - | 248-252 |

The Ca/0u cell is no closer for any form. g3's remaining 8 bytes: the original keeps the division constant 0x66666667 in
`t5` from before the loop (loop-invariant motion) and starts the next `rest / 10` in the delay slot of the `blank_zero`
test; the goto loop is not a loop to cc1's loop pass, so the constant is rebuilt (lui/ori) at each of its three uses, and
each structured loop that would hoist it costs more elsewhere (64+).

Permuter run 1 (search `261216-172932-333d86`, 30 min, 4 cores, seeded with g3): base score 1351 -> 1107. None of its
outputs is usable: 1107 and 1132 delete `i`'s initialisation (the loop reads an uninitialised `i`), 1206 stores
`packet[1]` before `packet` is set, 1219 wraps the draw in `do { } while (0)` (a style device, and no closer once
reduced). g3 stays the best plain form at 244 of 236 bytes, so nothing lands: the function keeps its committed body
(`docs/hard.md`-class stop: the loop-invariant 0x66666667 hoist needs a structured loop that costs 64+ lines elsewhere).

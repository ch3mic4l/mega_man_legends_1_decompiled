# m7-regperm1: farm permuter on two register-only main residuals

From the settings study (setstudy1, "Batch plan" item 3). Base `a6ddb4985` (decomp, no master merge).

| function | file | before | after | result |
| --- | --- | --- | --- | --- |
| `func_8002F420` (now `Pool_free_or_shift`) | `game_8002D004.c` (G32) | 99 lines, score 973 (by name 71 / 813) | MATCH | MATCHING by C forms; no permuter run needed |
| `func_80015DB4` | `game_800155A4.c` (G0) | 18 lines, score 300 | 18 lines, score 300 | stays FUNCTIONAL; permuter best uses refused devices only |

## func_8002F420 (MATCHING)

The register differences (v in s3 against s4, the 64-record loops' pointer and counters in s1/s0/s4 against s2/s1/s0) came from the
variables, not the code shape. Measured by name (`tools/diff.py --nonmatching --by-name`):

| form | lines | score |
| --- | --- | --- |
| committed FUNCTIONAL C (one `rec`, `bank` pointer) | 71 | 813 |
| bank word as `Pool_class80_in_use[j]` | 89 | 563 |
| that, outer `i` / inner `j` in the 64-record loops | 110 | 720 |
| that, one `obj` pointer for the 64-record loops only | 179 to 199 | 2,907 to 4,612 |
| one record pointer per block (8 pointers), inner `i` | 79 | 483 |
| one pointer per block, outer `i` / inner `j` | 34 | 210 |
| one pointer per pool (the two 64-record blocks share theirs), outer `i` / inner `j`, `Pool_class80_in_use[i]` | 16 (relocation offsets only) | 80 -> MATCH in the real build |

The last form is plain C: each pool's record pointer is its own local (`rec02` .. `rec100`, named by the pool's bit), the two loops over
the same 64-record pool share one, and the bank word is the array element. devicelint and formlint: no findings.

## func_80015DB4 (stays FUNCTIONAL)

The only real difference is the ordering-table tail: the asm computes `base + idx` twice (`addu t1,a1,a0` for the tail, `addu a0,a0,a1`
then `addiu a0,a0,0x3FFC` for the head) with the table base in a0; the C folds `base + 0x3FFC` first, so the base takes a1. About 20
forms, all by name: two-dimensional extern `u32 Main_ordering_tables[2][0x1000]` (row pointer, `&[i][0xFFF]`, `[i] + 0xFFF`), flat indexes
(`[(i << 12) + 0xFFF]`, `+ ((i << 12) + 0xFFF)`, `[i * 0x1000 + 0xFFF]`), a buffer-index local (`s32`, `u32`, `u8`), a typed table
pointer local, head/tail locals in both orders, the display buffer pointer inline or set first: all 300, or worse (330 to 2,329).

Permuter: job `bf6uv1j7` (`tools/permute_farm.py func_80015DB4 --time 25m --deadline 1800 --cores 8 --where nfs`), on dl360, 333 s
queued, 1,500 s of search (rc 124 = the time limit), peak 851 MB, 76,994 iterations. Permuter score 120 (base) -> 110. The best output
(`output-110-1`) needs three refused forms: a `do { } while (0)` block around the calls `func_80051BE4(); Player_records_update();`, the shift
written as `- (-(byte << 14))` and a pointer local `new_var` to the scratchpad byte used once. Its diff against the base:

```
+  u8 *new_var;
-  func_80051BE4();
-  Player_records_update();
+ do { func_80051BE4(); Player_records_update(); } while (0);
-  ot = ((u8 *) Main_ordering_tables) + (*SCRATCH0 << 14);
+  ot = ((u8 *) Main_ordering_tables) - (-(*SCRATCH0 << 14));
+  new_var = SCRATCH0;
   ... addr = &((u32 (*)[0x1000]) Main_ordering_tables)[*new_var][0xFFF] ...
```

(`SCRATCH0` stands for `(u8 *)(0x1F800000 + 0)`.) Not applied. The sibling `func_800137D4` (game.c, title scene) has the same tail
and the same residual (13 lines, score 285); a form found for one should be tried on the other.

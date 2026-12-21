# m7-mainclip1 (lane 4, r1): the wall-clip box tests of `src/main/collide_moji_hud.c`

None converted. All seven are called from the `Map_box_tests` table (tablecheck applies). Figures: `tools/diff.py FUNC --nonmatching` after
`ninja` (differing lines include reloc-only `i` lines). The lane6 recipe (distances in both arms, call per arm, nearest edge as an abs compare)
was tried; it does not reach the original's block layout here.

| Function | Size | At HEAD | Best tried | Blocker |
|---|---|---|---|---|
| `func_8004E490` | 704 B | ~135 lines, ~680 B | 122 lines, 688 B (separate `box[0] += off; x0 = box[0];`) | the original extends each field right after its `sh` and does not hoist the box loads; no source form (nested `box[0] = x0 = box[0] + off`, compound `x0 = box[0] += off`, separate statements, qa/qb temporaries: 130 / 123 / 122 lines) reproduces that prologue |
| `func_8004E750` | 704 B | 134 lines | not retried | same prologue as E490 (shared sibling shape) |
| `func_8004ECD0` | 704 B | 136 lines | not retried | same prologue as E490 |
| `func_8004EF90` | 448 B | 97 lines, 412 B | not retried | 36 B short: the original keeps work the C folds |
| `func_800501E8` | 536 B | 92 lines, 532 B | 63 lines, 528 B | tail as `if (D2 == 0 \|\| (ax = abs(e[0]), e[1] >= 0 ? ax < e[1] : ax < -e[1])) { xz move; return 0; } y move; return 1;` fixes the block layout but needs a comma expression (a device), and the switch prologue still differs (target fx=a1, x=v1, fz=a0, z=v0; ours fx=v1, x=a2, fz=v0, z=a0; cases 0 and 1 separate, 2/3 share the x load) and the abs of `e[0]` is loaded before `e[1]` in the original. Other tails: duplicated inline abs 69 lines / 548 B; `(ax = abs) < (e1 >= 0 ? e1 : -e1)` 69 lines / 508 B (branchless); xz move duplicated into the `if` arm 90 lines / 512 B |
| `func_8004FF14` | 724 B | 120 lines, 768 B | not retried | 44 B over; its tail is the committed 501E8 tail, so the same layout gap applies |
| `func_8004F150` | 764 B | 152 lines, 736 B | not retried | 28 B short; largest gap of the family |

No function came within 8 lines, so no farm permuter run was spent. Next try if a lane revisits: fix 501E8's switch register allocation first
(the switch shape is shared by FF14 and F150), then the tail layout without the comma expression.

## r2 (2026-10-27): figures for every shape tried

Format: differing lines / bytes (target in the header). None came within 8 lines, so no farm permuter run was spent, and no C was kept
(HEAD's bodies and functests are unchanged).

Common finding: with `u16 *p = (u16 *)box; s32 x0, x1, y0, y1; x = p[i] +- sp; p[i] = x; x = (s16)x;` gcc keeps no extra frame and the head
is closest to the original. `s16` locals make gcc keep a raw and an extended copy (extra frame and moves).

**`func_800501E8`** (536 B, ~50 min): r1 baseline (comma) 63; r1 table 92/536; v1 94; v2 90; v3 78/532 (best head); v4 94; v5 94/532;
v6 82/532; v7 94/532; v8 78/532; v9 77/544; v10 78/544; v11 (if/else-if chain) 97/500; v12 (two switches/ternary) 95/516; t1 (`||` chain,
abs before the D2 test, xz-move first, no comma) **51/528**; t2 68/500; t3 80/512; t5 82/532; t6 59/548; t8 57/508; t9 57/508; t10 58/500;
t11 58/500. Case orders 1023 and 0132: 82/532; 3210: 89/524; 2301: 84/532; 0213 and 1032: 86/532. v7 with all 48 declaration orders of
(fx, fz, x, z, ax, az): 94/532 each. Gaps left in t1: dx/dz should live in a1/a0 with arg0 staying in a3; cases 0 and 1 need separate loads;
the e0 to v0 / e1 to v1 abs pattern. The FF14 findings (inline loads, e1 local, `ae` abs local) were not applied back to 501E8.

**`func_8004FF14`** (724 B, ~60 min): baseline 120/768; f1 92/768; f2 79/768; f3 77/756; f4 42/744; g1 41/728; g2 42/744; h1 41/728;
h2 41; h3 41/728; i1 49/696; i2 49/696; i3 **32/708**; j1 36/708; j2 36/708; j3 49/696. i3 is the best (inline loads, e1 local, `ae` abs
local); left: the abs-block register choice (e1 in a0, `move v1,a0` copy, the `bgez` delay-slot compare form), 16 B short.

**`func_8004F150`** (764 B, ~40 min): baseline 152/736; k1 (separate statements, s16 locals) 152/736; k2 (u16 locals, s16 casts at uses)
152/736; k3 (s32 locals, `(u16)box[i]` loads first, `-=`, store, `x = (s16)x`) 144/704; k4 (k3 interleaved per field) 144/704; k5 (s16
locals, u16 loads) 152/736; k6 (`u16 *p`, s16 locals) 152/736; k7 (`x = (s16)(p[i] - sp); p[i] = x`) 143/708; k8 (`x = p[i] - sp;
p[i] = x; x = (s16)x`) **135/704**; k9 (loads, subs and stores, then extends) 144/704; k10 (`<<16>>16` extend) 135/704. Left: in-place
extend vs extend via a temp, register assignment of x0/x1/y0/y1, the px/py loads hoisted into the prologue, the lui/ori 0xf0 register.

**`func_8004EF90`** (448 B, ~40 min): base 97/412; e1 (k8 prologue, s16 px/py) 93/408; e2 97/416; e3 93/408; m1 (inline `(y1-y0)`,
`(x1-x0)`, no dy/dx locals, py first) 93/408; m2 (`m = y0 + dy/2 - py`, abs by `-d`, px after dx) 90/408; m3 93/408; n1 (ternary abs)
93/408; n2 (if/else abs) 91/436; n3 93/408; n4 (dx/dy at top, per-block inline `(x1-x0)`, `(y1-y0)`) **88/412**; n5 (n4, if/else abs)
88/444; n6 88/412; n7 90/408. Left: the target loads py/px late and reloads px before the xl test, recomputes `x1-x0` per block, and
uses a different register assignment.

**`func_8004E490`** (704 B; HEAD ~135 lines, r1 best 122/688; ~40 min over both sessions): c1 (`u16 *p`, s32 locals, store then
`x = (s16)x`) 132/716; c2 (s16 locals, s32 temp `ta = box[i] +- sp; box[i] = ta; x = ta`) 140/724; c3 (s32 locals, `(u16)box[i]`,
`<<16>>16` extend) 131/712; d1 (per-field s16 temp `a`, store then `x = a`) 140/724; d2 (local `s16 b[4]` copy, write back) 150/788;
d3 (all four loads, then all four stores) 134/684; d4 (sign-selected `sa..sd` sums in the if/else, one common add and store block)
141/664; d5 (s32 temp `v` per field, store then extend into the s16 local) 140/724; d6 (fields processed y1 first) 136/684. A d7
(`p[i] +=`/`-=` then `x = p[i]`) did not compile as written and was not measured. Target prologue: load `box[0]` and the scratchpad
offset, add/subtract, `sh`, `sll; sra` into t2 at once (x0=t2, x1=t3, y0=a3, y1=t5), next box field loaded before the subtract; y1's sum
is extended into t5 but stored from the unextended v1. Ours schedules the `sll` before the `sh`, delays the `sra`, and interleaves the
lui/lhu loads differently; no source shape moved this. E750 and ECD0 are mirror images with the same prologue and were not retried.

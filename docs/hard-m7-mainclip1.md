# m7-mainclip1 (lane 4, r1): the wall-clip box tests of `src/main/game_800485E4.c`

None converted. All seven are called from the `D_8008AA24` table (tablecheck applies). Figures: `tools/diff.py FUNC --nonmatching` after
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

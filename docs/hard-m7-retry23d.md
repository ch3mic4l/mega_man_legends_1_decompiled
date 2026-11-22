# m7-retry23d: stage FUNCTIONAL retries, st16 to st1f (lane swfix)

Task m7-retry23d r1 (mml-coder5, branch `swfix`, BASE 5e99cb6a32ec2ec932156b4b29044901594189bc, no master merge). Pool: the
`#ifdef NON_MATCHING` functions of st16..st1f, smallest first, minus the functions m7-retry22d tried, the files the open branches
(farmhits, decomp, lane3, lane4, lane6) change against master and the files this branch changes against master. 12 tried:
11 MATCHING, 1 kept FUNCTIONAL (below).

## Kept FUNCTIONAL

| overlay | function | size | best honest form | figures | why it misses |
|---|---|---|---|---|---|
| st1a | `func_80117B0C` (`text_80113460.c`) | 76 B | the plain body (`func_80117AB4(rec); rec->f08++; func_80118138(rec, owner);`), unchanged | 2 lines (score 10), 76 vs 76 B (`tools/diff.py --nonmatching`) | The original reads f08 through `a0` (`move a0,s0; lbu v0,8(a0)`), cc1 through `s0`. No ruling lifts it; the only earlier match was an extra argument through an unprototyped cast (UB, refused). Earlier farm permuter runs (95,000 iterations, m7-farmhits12) found nothing, so no new run. Its functest (`st1a_actor_init.c`) stays. |

## Found work (not tried: needs a shared type or another lane's file)

- st1d `func_8011309C` (412 B, `text_80112BB0.c`): its +0x15C word is already the macro, but it also needs StgRec +0x310 as a point
  (x, y, z halfwords; `stgrec.h` has `s16 f310, f312; s32 f314`) and +0x318 as two halfwords (`s32 f318`). Its +0x30C word
  (0x08880000 over f30C/f30E) fits `STG_SET_HALF_PAIR`. `include/ovl/stgrec.h` is lane6's while m7-d16macros1 is open.
- Twins of the promoted functions, outside this task's files: st06 `func_8010C3CC` (`text_80107B94.c`, copy of the st1a one);
  st1a `func_80111F40` / `func_80111F60` (`text_8010C530.c`, changed on another branch) and the st17 `func_80107478`,
  `func_80107498`, `func_801084C4`, `func_801084E4`, `func_801098B4`, `func_801098D4` (`text_8010702C.c`, `text_80109334.c`, changed on
  another branch): the same table setters as st1a `func_80117910` / `func_80117930`, whose MATCHING form (a typed track-pair view plus
  the table store at the load, 11-09) should carry over. They share the functest `st17_St17_group_06_reset_first_text_cursor.c`.
- st1a `func_80117910` / `func_80117930` (MATCHING now) could get names once their owner's kind is known; their callers are in
  `text_80117BCC.c` (another branch).

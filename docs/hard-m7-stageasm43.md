# m7-stageasm43 r1: st00/st17 inventory and retries

The inventory at merge `b675a21e9` found no plain `INCLUDE_ASM` functions in either overlay. `tools/next.py --segment st00 -n 1000 --all` and the corresponding st17 command each report zero; a source conditional-stack scan found 24 and 22 guarded ASM arms respectively. Thus there are no plain-ASM families to recheck or convert in these two overlays.

| Function | Start → end lines | Form and bytes (C / expected) | Result |
|---|---:|---|---|
| st17 `func_80111AB8` | 31 → 31 | FUNCTIONAL, 664 / 668 | Remeasured score 250; jump-table destinations and code size differ. Moving the common f50 store after the branch worsened it to 37 lines, 660 / 668 bytes, score 1295; retained original. |
| st03 `func_8010AA28` | 32 → 32 | FUNCTIONAL, 352 / 356 | Remeasured score 1098; switch layout and jump-table destinations differ. Caching the state for the switch worsened it to 40 lines, 348 / 356 bytes, score 1423; retained original. |
| st17 `func_80115C24` | 32 → 32 | FUNCTIONAL, 1092 / 1096 | Remeasured score 905; control flow and scheduling differ. Direct global access instead of the level pointer worsened it to 38 lines, 1100 / 1096 bytes, score 1585; retained original. |

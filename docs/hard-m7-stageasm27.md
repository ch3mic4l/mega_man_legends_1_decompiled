# m7-stageasm27: stage overlay second pass

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80119B78` | st06/text_80117290 | 272 / 276 B | 7 (score 385) | FUNCTIONAL: allocates and links a child into slots 3..6; field-store scheduling and frame differ. `st06_func_80119B78` checks the allocation and exhausted-pool paths; changing the child kind byte from 0x20 to 0x21 fails 12 checks. Farm permuter uo02qeva ran 1,800 s (271,053 iterations), best score 80, no match. |

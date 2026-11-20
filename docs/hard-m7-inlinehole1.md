# m7-inlinehole1 r1

| Function | Expected bytes | Frame and measured forms | Farm permuter | Disposition |
|---|---:|---|---|---|
| `main:func_8002D9A0` | 740 | The `0x50` frame has no accesses at `sp+0x3C..0x47`. The fog color uses `sp+0x38..0x3B` and the saved registers begin at `sp+0x48`. With relocations resolved against the linked ELF, the baseline C gave 124 differing lines (score 6,922, 824 B). Extracting corner projection into an inline helper gave 154 lines (8,165, 820 B). An inline packet writer gave 107 lines (4,918, 828 B). Reusing the queue input slots for the corner vectors, with separate input snapshots and `gte_ldv0`, gave 37 differing lines (694, 752 B) and reproduced the target frame and save slots. The VZ high-half initialization, queue reload and register allocation still differ. | `oenvbr38` (`j1566`), 8 cores, 1,800 s, 138,710 iterations. Permuter score 20,565 → 17,350. | FUNCTIONAL. The existing body and functest stay in place. |

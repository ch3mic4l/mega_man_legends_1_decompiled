# m7-stageasm40 r1 retry figures

Figures are `diff.py --nonmatching` against the expected symbol. No function below was promoted; the existing FUNCTIONAL bodies and tests remain.

| Function | Start → end lines | Form and bytes (C / expected) | Result |
|---|---:|---|---|
| st00 `func_801129D4` | 8 → 8 | FUNCTIONAL, 224 / 224 | Score 90. Farm permuter j400 best score 30, moving the state increment ahead of the other initialization stores; this scheduling device was rejected. |
| st17 `func_8010B68C` | 6 → 6 | FUNCTIONAL, 280 / 280 | Score 274. Farm permuter j401 best score 225, not a match. The target leaves the sixth argument of `func_80105530` unset; omitting it in C conflicts with the callee's prototype. |
| st00 `func_80112F70` | 14 → 14 | FUNCTIONAL, 160 / 160 | Score 601. Target frame 0x80 versus 0x28 in C; unused frame padding is a device. |
| st17 `func_801136C4` | 19 → 19 | FUNCTIONAL, 344 / 344 | Score 800. Replacing the two sign branches with conditionals retained score 800; reversing the x/y calculation order worsened it to 1095 and 348 / 344 bytes. Register allocation and scheduling remain. |
| st17 `func_8010A884` | 20 → 20 | FUNCTIONAL, 328 / 328 | Score 1108. Direct typed indexing of the angle table worsened it to 45 lines, score 2132, 336 / 328 bytes. Register allocation and scheduling remain. |
| st03 `func_8010D400` | 22 → 16 | FUNCTIONAL, 176 / 192 | A state switch reduces score 1094 to 494. The remaining differences include code size and scheduling. |
| st03 `func_8010B6D0` | 23 → 23 | FUNCTIONAL, 292 / 268 | Score 1905. Chaining the zero initializations leaves the same result; size and store scheduling differ. |
| st17 `func_80115274` | 27 → 27 | FUNCTIONAL, 348 / 348 | Score 135. Natural x/y/z rotation store order worsens it to 42 lines, score 605; original order is scheduling-driven. This function has no functest and needs one. |
| st17 `func_80118578` | 28 → 28 | FUNCTIONAL, 212 / 212 | Score 740. Direct flag updates produce 10 lines but worsen the score to 890 and size to 208 / 212, so the existing form remains. |
| st03 `func_8010AB8C` | 29 → 27 | FUNCTIONAL, 384 / 368 | Switching directly on the byte state removes two differing lines and reduces score 1729 to 1719. Size and scheduling still differ. |

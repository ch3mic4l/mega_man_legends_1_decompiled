# m7-mainfresh2 r1 · Main FUNCTIONAL retries

BASE `0314d4600a119102b91fb141611ae588822bab6e`. Measurements use the normal PS1 unit compiler, then compare the object to the expected function with linked addresses. Baselines use the guarded build. Candidate measurements remove the target's guard in scratch. Columns give differing lines, score and compiled/reference bytes. A zero-line candidate also needs a match in the linked build.

| Function | BASE lines / score / bytes | Best measured form and remaining work |
| --- | --- | --- |
| `func_8002E3D0` | 214 / 14197 / 992:984 | Direct next-vertex loads give 211 / 16570 / 952:984. A countdown gives 220 / 14928 / 1012:984. The GTE path still schedules many loads and stores differently. [mainretry4](hard-m7-mainretry4.md) |
| `func_800272D0` | 140 / 6110 / 908:936 | BASE leads. Direct stride gives 143 / 6515 / 908:936 and a phase cursor gives 173 / 6442 / 900:936. [mainretry4](hard-m7-mainretry4.md) |
| `func_80027F78` | 116 / 4905 / 860:932 | BASE leads. Walking the scratch cursor gives 117 / 6035 / 864:932 and changing the shade gate gives 121 / 5675 / 864:932. Register lifetimes and materialization of the scratch base still differ. [mainretry4](hard-m7-mainretry4.md) |
| `func_80047354` | 71 / 3948 / 868:848 | A defined local word snapshot gives 67 / 4765 / 768:848. `memmove` gives 74 / 5180 / 772:848. The source and destination may overlap, and the three original copy tails cross-jump in C. [retry32a](hard-m7-retry32a.md) |
| `func_800238B4` | 113 / 4361 / 812:852 | An end-pointer loop over the scene pool gives 109 / 4903 / 820:852. The unsigned frame-timer snapshot gives 111 / 4351 / 812:852, the lowest score. Guard-first continues give 116 lines. [retry38a](hard-m7-retry38a.md) |
| `func_80018534` | 156 / 6773 / 812:796 | Select the bearing in one place for 133 / 6105 / 804:796. The quad cursor gives 131 / 5655 / 824:796. [solsw69](hard-m7-solsw69.md) |
| `func_8003A918` | 122 / 8694 / 808:780 | A normal while loop gives 122 / 8309 / 808:780. Sequential maximum selection gives 149 / 14354 / 636:780. [mainretry4](hard-m7-mainretry4.md) |
| `func_80040818` | 125 / 4169 / 760:724 | BASE leads. Complete probe snapshots give 133 / 5369 / 744:724. Combined floor guards give 127 / 4629 / 760:724. [mainretry4](hard-m7-mainretry4.md) |
| `func_8003EEC0` | 6 / 225 / 712:712 | Removing the wrapper reduces the visible diff to 1 / 200 / 712:712. Split guards, explicit fallback, F1, separate mode constants and local result forms leave `li a1,2` in a call delay slot where the target moves the saved object into `a0`. The tested-bit argument gives 3 / 215 / 712:712, and duplicate arms give 28 / 445 / 712:712. [mainrule1](hard-m7-mainrule1.md) |
| `func_80033F04` | 98 / 3498 / 780:696 | Separate vector-selection branches give 79 / 3178 / 780:696. Matrix grouping gives 100 / 3518 / 780:696. [mainmid1](hard-m7-mainmid1.md) |
| `func_80019210` | 42 / 235 / 692:692 | **FAKEMATCH**, named `Load_screen_bands_close`, 0 / 0 / 692:692. Use the same active packet variable for the two bands, typed color lanes and a plain counter decrement. The one-use display address is the D7 device. [retry41m](hard-m7-retry41m.md), [ptrorder](../hard-ptrorder.md) |
| `func_8001B89C` | 100 / 4574 / 676:688 | A request-offset snapshot gives 88 / 4314 / 676:688. A post-test ramp gives 91 / 4914 / 676:688. Preserve the reads of the tick and volatile flag. [mainmid1](hard-m7-mainmid1.md) |
| `func_8002E7A8` | 116 / 6815 / 548:680 | BASE leads. Typed cursor and slot ID give 140 / 7635 / 520:680. The prior exact form needs false array extents and scalar extern declarations that the R3 rulings refuse. [swfix23](hard-m7-swfix23.md) |
| `func_800414F0` | 39 / 1742 / 596:604 | Defined unsigned packing with signed high-half extraction gives 42 / 2342 / 596:604. The margin-step form gives 43 / 2227 / 596:604. BASE can left-shift negative signed values. [mainmid1](hard-m7-mainmid1.md) |
| `func_80038648` | 86 / 3778 / 628:588 | Grouping gives 81 / 3748 / 628:588 and countdown gives 82 / 3963 / 628:588. The table-end indexing and overlay declarations still lack valid C bounds and types. [solsw57](hard-m7-solsw57.md) |
| `func_8003606C` | 58 / 3075 / 520:552 | BASE leads. The player X/Z snapshot gives 104 / 5830 / 512:552. Removing the always-true guard in a diagnostic gives 109 / 7980 / 488:552 and loses the read. [mainretry4](hard-m7-mainretry4.md) |
| `func_80061A2C` | 111 / 7778 / 528:548 | A normalized sprite predicate ties BASE. A numeric packet cursor gives 115 / 7068 / 524:548. [ptrorder](../hard-ptrorder.md) |
| `func_80061E0C` | 90 / 3661 / 552:540 | Explicit tag masks retaining the ordering-table reload give 66 / 2914 / 540:540. A numeric address across the number calls gives 86 / 3626 / 552:540. Combining the final UV store gives 102 / 4591 / 548:540. [retry38a](hard-m7-retry38a.md) |
| `func_80027D94` | 31 / 1360 / 464:484 | Late count and two streams give 28 / 670 / 472:484, but fail to reload bias after a potentially aliasing packet store. The reload version gives 29 / 1060 / 472:484. A follow-up with three cursors and a volatile store gives 28 / 1065 / 488:484, and the best size-exact form gives 30 / 1225 / 484:484. Keep the initial RTPT on a zero count. [retry32a](hard-m7-retry32a.md) |
| `func_80035724` | 17 / 1000 / 432:452 | BASE retains an unruled 16-byte unused pad. Typed count pointers give 19 / 875 / 440:452 and a shared index gives 22 / 690 / 436:452. The pad-free count and z-store forms give 30 / 1186 / 432:452. The target retains distinct arm addresses through the z store. [mainrule1](hard-m7-mainrule1.md), [solsw59](hard-m7-solsw59.md) |

Every row except the loading-screen bands remains FUNCTIONAL.

## Permuter submissions

All searches use `tools/permute_farm.py --where any`, limited to 1,800 seconds after start. The task report records completion and collection.

| Function and seed | Job |
| --- | --- |
| `func_8003EEC0`, BASE | `ozovmldp` |
| `func_8003EEC0`, distinct mode snapshots | `p0hd3fy6` |
| `func_80019210`, BASE | `ozpiyr6s` |
| `func_80035724`, BASE | `ozov31oa` |
| `func_80035724`, pad-free | `p0hd31a0` |

## 2026-11-22 m7-mainretry6 r1

`Effect_scale_start` (848 B) remains FUNCTIONAL. R1 matrix pad and matrix-view splits increased the diff. A scratch-only PS1 eight-byte aggregate assignment with a PC overlap-safe copy measured 39 changed diff lines, score 2,210, and 804 of 848 bytes. The signed-byte selector variant reached 38/2,010/804. The original takes a snapshot before writing a potentially overlapping destination, as exercised by two fixture placements. R3 still bars the incompatible spray view over live matrix state. Distinct switch-exit stores and an extra stack store remained. No near-match farm run.

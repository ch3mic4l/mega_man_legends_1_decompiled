# m7-stageasm34: stage overlay families

| Family | Form | Distance and reason |
| --- | --- | --- |
| st0a `func_8010AC9C`, st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558` | FUNCTIONAL, original assembly retained | device-free forms: st0a/st10 37 lines (score 3590), st0c/st11 38 lines (score 3595), each 368 vs 316 bytes; separate field stores replace word stores, and store scheduling differs. The earlier score-zero form required a scheduling device (hard-m7-smallasm2). The model test exercises all four copies and changes the descriptor during `func_80036478`. |
| st0a `func_8010B548`, st0c `func_801084C8`, st10 `func_801081EC`, st11 `func_80106E04` | FUNCTIONAL, original assembly retained | device-free forms: each 116 lines, score 6709, 544 vs 456 bytes; typed field accesses and copied coordinate arrays change loads, stores and call scheduling. The model exercises both arms, angle boundaries and independently known pitch values across all four copies. |

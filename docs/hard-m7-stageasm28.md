# m7-stageasm28: st0a and st14 remainder

Range base: `efef81e78` (merge of master). Scores are `tools/diff.py --nonmatching`, with expected symbol sizes from the split objects.

| Function | Result | Figure | Difference / evidence |
|---|---|---|---|
| st14 `func_80105578` | FUNCTIONAL | 7 lines, 708 vs 708 B, score 35 | The packet-colour expression changes the order of shifts; other displayed differences include displaced branches. Farm job `vqtndyf8` finished, but its run folder was gone when collected, so no candidate was available. |
| st14 `func_8010AF40` | MATCHING since m7-stagerule1 F274 (the st09 `func_8010CDEC` body, as in st0e/st13/st1d; was FUNCTIONAL) | 24 lines, 708 vs 724 B, score 1100 (old form) | The 2026-11-02 stagerule1 ruling explicitly allows complete duplicated if/else arms, including the repeated reset and animation call; it overrules this row's former refusal. MATCHING retained (724 B, zero differences); typed views and unsigned low-word turn arithmetic remain. |
| st14 `func_8010D984`, `func_8010D9F8` | ASM, architectural question | 112 B + 56 B | Shared tail: the first falls through with saved-register state, and the second is separately called from `func_80102F6C`. Fusing the split removed a referenced symbol and failed to link. See `docs/hard.md:791`; an entry/ABI policy is needed. |

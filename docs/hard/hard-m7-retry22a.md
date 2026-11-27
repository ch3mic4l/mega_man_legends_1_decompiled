# m7-retry22a r1: stage FUNCTIONAL retries, smallest first (farmhits)

Range base `5d912fc46`. Twelve functions became MATCHING in r1; r2 (from `90574acd0`) took st00 `func_80113C30` back to
FUNCTIONAL (review r1 P2), so eleven stay MATCHING. This file holds the small candidates that were looked at and left
FUNCTIONAL, with their figures.

| function | size | form measured | figures | why it stays |
| --- | --- | --- | --- | --- |
| st1a `func_80111F40` (`text_8010C530.c`) | 32 B | plain `f08 = 0; f09 = 0; word = D_80132164[arg1];` (11-09 load-then-store) | 3 differing lines, score 65 | the plain order does not match, and the word store at +0 is a cast word store over the byte fields f00..f03 (refused 11-04, D14/D16); no honest typed word at +0 exists in `StgRec` |
| st00 `func_80113C30` (`text_80111718.c`) | 104 B | r2: plain `fx->f1E = 0; fx->f1C = rec->f38.x;` (the original's store order) | 2 differing lines, 108 B vs 104 B, score 160 (a `nop` after the f38.x load, which cannot rise above the f1E store) | the f1C-first order matches but swaps two independent stores (refused, review r1 P2 / 11-09 ruling); the carry temp is refused (11-02); FUNCTIONAL with functest `st00_func_80113C30` |
| st1a `func_80111F60`, `func_80117910`, `func_80117930` | 32 B | same shape as `func_80111F40` (not measured separately) | | same: carry temp, cast word store over f00..f03 / f04..f07 |
| st03 `func_8010D3E4` | 28 B | | | shares its first `nop` with `func_8010D400` (a splat change, `docs/hard-ptrorder.md`) |
| st1a `func_80117B0C` | 76 B | | | earlier 95,000 permuter iterations found nothing (register order; `docs/hard/hard-m7-farmhits12.md`) |
| st13 `func_80107D40` | 96 B | | | no honest form (`docs/hard/hard-m7-farmhits1.md`) |
| st19 `func_80111C08` | 100 B | | | carry temp, re-refused 2026-11-08 (byte-offset cast read) |
| st0b `func_80103858` | 104 B | | | a typed pointer passed once (D7, the 2+ calls ruling does not reach it) |
| st1a `func_8012C1C0` | 104 B | | | 17 differing lines (register order, byte sign extensions) |

Found work (not done here): a typed word view of the first record words (StgRec +0 and +4, written as one word from a
table in the st1a quartet above) would be struct work in `include/ovl/stgrec.h`, which lane6 has open.

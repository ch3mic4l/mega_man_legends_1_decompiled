# m7-stagefam8 r1: the 200/236/340 B stage families (st09/st0e/st13/st14/st1d)

Range base: `05d2299b0` (merge of master `b0326eba2`). No compiler flags or cuts changed.

## Census and history (step 0)

Members from `tools/families.py --json` at the base. Lines off are from
`tools/diff.py FUNC --nonmatching --unit <unit>` on the current `#ifdef NON_MATCHING` body
(score in brackets). "Best earlier form" pools the `docs/hard*.md` records. All three
families had a permuter search in an earlier round, so this round runs no permuter.

| family | member | state at base | lines off | best earlier form | permuter run |
|---|---|---|---|---|---|
| 200 B (calls `func_800322A8`) | st09 `func_8010C7F4` | ASM | – | – | y (earlier) |
| | st0e `func_8010402C` | ASM | – | – | y (earlier) |
| | st13 `func_8010E244` | FUNCTIONAL | 15 (715) | families2: 32 lines, permuter best 700; families10: typed `StgRgb` view 18 lines (1040), temp for the incremented byte 16 | y (families2, hard.md:797: permuter 800, manual 1810) |
| | st14 `func_8010A948` | FUNCTIONAL | 16 (1145), 196 vs 200 B | stageasm5/7/18 | y (earlier) |
| | st1d `func_80109F78` | FUNCTIONAL | **15 (415)**: closest | stageasm18; smallasm1 26 lines; stagefam1: "duplicate blue load, increment scheduling and signed -0x8000 OR; prior permuter results worse or non-equivalent" | y (earlier) |
| | st1d `func_8010EB88` | FUNCTIONAL | 15 (415) | same body as `func_80109F78` | y (earlier) |
| 236 B | st09 `func_8010C8BC` | ASM | – | – | y (earlier) |
| | st0e `func_801040F4` | ASM | – | – | y (earlier) |
| | st13 `func_8010E30C` | FUNCTIONAL | 15 (225) | families2:46: 30 lines, 240 vs 236 B (1407), permuter 8 min best 595; stageasm18: 232 vs 236 B, 15 lines | y (families2) |
| | st14 `func_8010AA10` | FUNCTIONAL | 13 (215) | stagefam1: "same blue reload/register issue plus heading reload after the call; prior permuter found no honest match" | y (earlier) |
| | st1d `func_8010A040` | FUNCTIONAL | **12 (435)**: closest | as above | y (earlier) |
| | st1d `func_8010EC50` | FUNCTIONAL | 12 (435) | same body as `func_8010A040` | y (earlier) |
| 340 B (local callee renamed per overlay) | st09 `func_8010C4A4` (callee `func_8010BED8`) | ASM | – | – | y (earlier) |
| | st0e `func_80103CDC` (callee `func_80103710`) | ASM | – | – | y (earlier) |
| | st13 `func_8010DEF4` (callee `func_8010D928`) | FUNCTIONAL | **15 (225)**: closest | families3:46: 25 lines, 336 vs 340 B (524); permuter score 310 only with `do{}while(0)` + statement expression (device, rejected); stagefam1: "prior near match uses empty do/statement expression; no new permuter" | y (families3) |
| | st14 `func_8010A5F8` (callee `func_8010A02C`) | FUNCTIONAL | 21 (750) | as above | y (earlier) |
| | st1d `func_80109C28` (callee `func_8010965C`) | FUNCTIONAL | 16 (190) | as above | y (earlier) |

The 340 B family's MATCHING caller is the 368 B family (st09 `func_8010C20C`, st0e
`func_80103A44`, ...); in st09 and st0e it passes `(u8 *)arg0`, so the 340 B prototype there
stays `(u8 *)` (prototypes follow the callers).

# m7-mainbig5: large main FUNCTIONAL retries

Inventory frozen before source probes at merge `36c84acf2acb8b3e398caa0be21330213e64213f` on 2026-10-31. All 56 main FUNCTIONAL symbols with expected size **over** 1,000 bytes are included. Measurements use each source's `configure.unit_compiler` flags and `tools/diff.py FUNC --unit UNIT --nonmatching`; no compiler setting changes. Start/end columns are differing lines, bytes are built/expected. All forms remain FUNCTIONAL unless explicitly updated below.

`tools/dupes.py --list` finds only two pairs within main among these symbols: `80023EA8`/`80026B04` and `8002466C`/`8002626C`. No candidate has a copy in the active overlays. Renamed Moji symbols were checked at `80057FF8` and `80059E74`. The task's protected smaller/ASM symbols are outside this inventory and remain untouched.

Newest hard log means the newest committed hard-log change mentioning the symbol (`git log -1 -G FUNC -- docs/hard*.md`); a collateral inventory or setting measurement may be newer than its substantive retry. Exclusion reasons cite that substantive record. Prior rejected experiments alone do not exclude an otherwise device-free function. The approved -G0 cut of `8001FE38` is already in place; the D1 collateral rows for `80018BB8`/`8001BB4C` do not require a new setting.

## Complete inventory and initial ranking

| Function | Unit | Start | End | Form | Built/expected B | Newest hard log | Eligibility / remaining difference |
|---|---|---:|---:|---|---:|---|---|
| `func_8002DEEC` | `game_8002D004` | 6 | 6 | FUNCTIONAL | 1248/1252 | `hard-m7-lane6.md` | EXCLUDED: protected: task requires FUNCTIONAL |
| `func_80049C54` | `game_800485E4` | 17 | 17 | FUNCTIONAL | 1028/1036 | `hard-m7-mainsixteenth1.md` | RETRIED: 68 typed cell/header/box/part and loop/load-order forms; baseline best, allocation remains (17 lines, score 330) |
| `Save_image_seal` | `game_80064060` | 19 | 19 | FUNCTIONAL | 1828/1828 | `hard-m7-mainuntried3.md` | RETRIED: typed footer, natural expression and loop forms; baseline best (19 lines, score 195) |
| `func_8002466C` | `game_800203A8` | 21 | 21 | FUNCTIONAL | 1352/1344 | `hard-m7-mainbig3.md` | EXCLUDED: unwritten GTE vector padding; defined C initializes it (hard-m7-mainbig3) |
| `func_8002626C` | `game_800203A8` | 21 | 21 | FUNCTIONAL | 1352/1344 | `hard-m7-mainbig3.md` | EXCLUDED: same padding-bound form as 8002466C (hard-m7-mainbig3) |
| `func_80050400` | `game_800485E4` | 22 | 22 | FUNCTIONAL | 1016/1032 | `hard-m7-mainuntried3.md` | RETRIED: typed records and nested/range/absolute-value conditions; baseline best (22 lines, score 685) |
| `Title_menu_tabs_draw` | `game_80014394` | 25 | 25 | FUNCTIONAL | 1360/1364 | `hard-m7-maintwelfth1.md` | RETRIED: shift signedness, shift/loop and branch forms; baseline best; 24-line alternative worsened score/size (25 lines, score 1115) |
| `func_80060618` | `game_8005ECE0` | 29 | 29 | FUNCTIONAL | 1256/1256 | `hard-m7-maintwentysecond1.md` | RETRIED: typed START state/player, nested branches and shared tails; baseline retained; 28-line/score-240 form shrank to 1252 B, so rejected (baseline score 358) |
| `func_800514FC` | `game_800485E4` | 45 | 45 | FUNCTIONAL | 1144/1140 | `hard-m7-mainfifth1.md` | EXCLUDED: real callee argument/alias form; historical one-argument PC-only form rejected (hard-m7-mainfifth1) |
| `func_8003AD14` | `game_80037534` | 49 | 49 | FUNCTIONAL | 1068/1068 | `hard-m7-mainfifth1.md` | RETRIED: typed index/table and load-order forms; baseline retained; 48-line form worsened score and lost 8 B (baseline score 272) |
| `func_8001AEF0` | `game_80017618` | 52 | 52 | FUNCTIONAL | 1028/1024 | `hard-m7-mainfourteenth1.md` | RETRIED: typed SEP/reverb records and natural mode/indexed conditions; baseline best (52 lines, score 405) |
| `Moji_cmd_CE_name_entry` | `game_800485E4` | 52 | 52 | FUNCTIONAL | 1320/1316 | `hard-m7-mainbig2.md` | RETRIED: real three-byte cell, destination and counter forms; baseline best (52 lines, score 1498) |
| `func_8004F44C` | `game_800485E4` | 57 | 57 | FUNCTIONAL | 1136/1136 | `hard-m7-mainuntried3.md` | IMPROVED: shared x-move tail, score 933 to 888 and exact symbol size; allocation/stack gaps remain; 32 natural tail/bounds/position forms |
| `func_80051F08` | `game_800485E4` | 66 | 65 | FUNCTIONAL | 1568/1568 | `hard-m7-maintwentythird1.md` | EXCLUDED: unused frame space needed for original frame (hard-m7-maintwentythird1) |
| `func_80046B34` | `game_80043F34` | 67 | 67 | FUNCTIONAL | 1032/1028 | `hard-m7-maintwentyfirst1.md` | RETRIED: real spray/scale records and counter forms; typed forms unchanged, narrow counters worse (67 lines, score 1880) |
| `func_8002EA50` | `game_8002D004` | 68 | 68 | FUNCTIONAL | 1096/1088 | `hard-m7-maintwentyfirst1.md` | RETRIED: ten typed spawn target/player and loop forms unchanged; final linked control 68 lines, score 2245; no source gain |
| `func_8001FE38` | `game_8001FE38` | 73 | 1 | FUNCTIONAL | 1348/1348 | `hard-m7-mainasm2.md` | IMPROVED: natural width-digit lookahead, all instructions match; final jump-table tail padding missing (1 line, score 5); promotion fails make check; retain FUNCTIONAL |
| `func_8002D50C` | `game_8002D004` | 78 | 78 | FUNCTIONAL | 1176/1172 | `hard-m7-mainthirteenth1.md` | EXCLUDED: unwritten vector halves and absolute/global setting gap (hard-m7-mainthirteenth1) |
| `func_8005ACA8` | `game_800485E4` | 78 | 78 | FUNCTIONAL | 1964/1964 | `hard-m7-lane6big16.md`, `hard-m7-lane6gap1.md` | EXCLUDED: absolute scalar versus real array at -G32; D1 gap (hard-m7-lane6gap1) |
| `func_80052B04` | `game_800485E4` | 79 | 78 | FUNCTIONAL | 1620/1620 | `hard-m7-mainuntried3.md` | RETRIED: 12 typed box/part/tail/scratch forms; baseline best; final linked control 78 lines, score 1121 (frozen 79/1126); linked-symbol normalization drift, no source gain |
| `func_800497CC` | `game_800485E4` | 87 | 87 | FUNCTIONAL | 1120/1112 | `hard-m7-mainsixteenth1.md` | RETRIED: typed collision cell/box/part and nested conditions; baseline retained; 85-line alternative worsened score 1097 to 1305 and shrank to 1104 B |
| `func_8002F420` | `game_8002D004` | 93 | 93 | FUNCTIONAL | 1124/1124 | `hard-m7-maintwentythird1.md` | RETRIED: new independent asm/literal test committed first; 20 typed pool/filter and nested forms worse; retain 93 lines, score 943 |
| `func_8004441C` | `game_80043F34` | 110 | 110 | FUNCTIONAL | 1308/1296 | `hard-m7-mainfifteenth1.md` | RETRIED: 32 typed fade bounds/limits, direct fields and shared-step/index forms; baseline best, score 1335 |
| `func_80053B40` | `game_800485E4` | 110 | 110 | FUNCTIONAL | 1976/1980 | `hard-m7-swfixst1b.md` | RETRIED: 64 nested gate/CD/handler, delay-chain, break and clip-argument forms; baseline best, score 2789 |
| `func_8006430C` | `game_80064060` | 120 | 120 | FUNCTIONAL | 1056/1040 | `hard-m7-mainfifth1.md` | RETRIED: 32 typed packet, nested guards, split dispatch and shared-texture forms; baseline best, score 3188 |
| `func_80020BB4` | `game_800203A8` | 120 | 118 | FUNCTIONAL | 1708/1700 | `hard-m7-mainfourth1.md` | IMPROVED: remove redundant vy initialization; Map_cell_cull writes it on both paths before GTE reads; 32 typed bounds/window/origin/guard forms; score 2106 to 1997 |
| `Debug_draw_text` | `game_800203A8` | 131 | 131 | FUNCTIONAL | 1048/1104 | `hard-m7-mainsixth1.md` | EXCLUDED: absolute globals versus gp-relative/array form; D1 gap (hard-m7-mainsixth1) |
| `func_800289A0` | `game_800203A8` | 133 | 133 | FUNCTIONAL | 1076/1088 | `hard-m7-mainbig3.md` | EXCLUDED: recorded parked constants/device-bound allocation (hard-m7-maintwelfth1); newer mainbig3 row is a collateral measurement |
| `func_8002A6E8` | `game_800203A8` | 137 | 137 | FUNCTIONAL | 1128/1152 | `hard-m7-maintwelfth1.md` | EXCLUDED: parked tag/link constants required by original allocation (hard-m7-lane6) |
| `func_80029608` | `game_800203A8` | 147 | 147 | FUNCTIONAL | 1052/1072 | `hard-m7-mainbig3.md` | EXCLUDED: constant-hoisting / GTE scheduling devices (hard-m7-lane6) |
| `func_8002EE90` | `game_8002D004` | 147 | 147 | FUNCTIONAL | 1304/1304 | `hard-m7-lane6gap1.md` | EXCLUDED: absolute scalar access versus real array; D1 gap (hard-m7-lane6gap1) |
| `func_8005C2B8` | `game_800485E4` | 154 | 153 | FUNCTIONAL | 1132/1128 | `hard-m7-mainfifth1.md` | EXCLUDED: absolute array access versus gp-relative scalar; D1 gap (hard-m7-mainfifth1) |
| `func_8005E144` | `game_800485E4` | 160 | 160 | FUNCTIONAL | 2228/2228 | `hard-m7-maintwentyfifth1.md` | RETRIED: 12 typed map-stage record, selected-row, index and allocation forms; baseline retained, score 1010; 165-line direct allocation form lost 4 B |
| `func_80018BB8` | `game_80017618` | 162 | 162 | FUNCTIONAL | 1620/1624 | `hard-m7-d1lane1.md` | RETRIED: 32 typed sin/cos pair, angle/quad pointers and state-chain forms; baseline best, score 2405 |
| `func_8004B6AC` | `game_800485E4` | 168 | 168 | FUNCTIONAL | 1824/1820 | `hard-m7-lane6.md` | RETRIED: 16 typed tile/box/part and scratch vectors; baseline best, score 5278 |
| `func_80034EB8` | `game_8003450C` | 173 | 173 | FUNCTIONAL | 1420/1444 | `hard-m7-maintwentysecond1.md` | EXCLUDED: unused SVECTOR frame local and early record walk (hard-m7-maintwentysecond1) |
| `func_80024F30` | `game_800203A8` | 176 | 176 | FUNCTIONAL | 2068/2072 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80023144` | `game_800203A8` | 179 | 179 | FUNCTIONAL | 1316/1320 | `hard-m7-lane6.md` | RETRIED: 16 typed title background/camera and coordinate-copy forms; baseline best, score 4710 |
| `Moji_cmd_E9_number_entry` | `game_800485E4` | 179 | 179 | FUNCTIONAL | 1832/1828 | `hard-m7-mainbig2.md` | RETRIED: 16 typed digit records, natural search/limit and blink forms; baseline best, score 5968 |
| `func_80025900` | `game_800203A8` | 181 | 181 | FUNCTIONAL | 2416/2412 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80023EA8` | `game_800203A8` | 188 | 188 | FUNCTIONAL | 1992/1988 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80026B04` | `game_800203A8` | 199 | 199 | FUNCTIONAL | 2000/1988 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80038894` | `game_80037534` | 207 | 207 | FUNCTIONAL | 2628/2616 | `hard-m7-maintwentysecond1.md` | EXCLUDED: unwritten blend-vector word and real callee argument mismatch (hard-m7-maintwentysecond1) |
| `func_80050C2C` | `game_800485E4` | 228 | 228 | FUNCTIONAL | 2256/2256 | `hard-ptrorder.md` | RETRIED: 16 typed trigger actor, sequential positions and nested gate/handler forms; all unchanged, score 1050 |
| `func_800477A0` | `game_80047318` | 261 | 136 | FUNCTIONAL | 1072/1064 | `hard-m7-mainbig3.md` | IMPROVED: 72 typed effect/motion/matrix and natural case forms; per-case updates/stores, direct signed fields, late matrix setup; score 18210 to 3970; register/branch differences remain |
| `func_8001BB4C` | `game_80017618` | 271 | 271 | FUNCTIONAL | 3232/3236 | `hard-m7-d1lane1.md` | RETRIED: four typed CD chunk header/state forms; header unchanged, state worse; baseline best, score 3990 |
| `func_8002C0C4` | `game_800203A8` | 279 | 279 | FUNCTIONAL | 1656/1744 | `hard-m7-maintwentyfourth1.md` | EXCLUDED: parked constants needed by original allocation (hard-m7-maintwentyfourth1) |
| `func_80029C18` | `game_800203A8` | 282 | 282 | FUNCTIONAL | 1480/1344 | `hard-m7-mainsixth1.md` | RETRIED: eight typed billboard/vertex and split-depth forms; baseline retained, score 19601; 287-line vertex form lowered score but worsened lines |
| `func_80022A94` | `game_800203A8` | 284 | 284 | FUNCTIONAL | 1500/1344 | `hard-m7-mainbig3.md` | RETRIED: eight typed quad/triangle index, UV and packet forms; all unchanged, score 17999 |
| `func_8002B644` | `game_800203A8` | 326 | 326 | FUNCTIONAL | 1728/1796 | `hard-m7-maintwentyfourth1.md` | EXCLUDED: parked constants needed by original allocation (hard-m7-maintwentyfourth1) |
| `func_8004A060` | `game_800485E4` | 343 | 343 | FUNCTIONAL | 3112/3116 | `hard.md` | RETRIED: 16 typed ramp bounds/probe/cell and natural tail tests; baseline best, score 2170 |
| `func_800346AC` | `game_8003450C` | 368 | 368 | FUNCTIONAL | 2368/2060 | `hard-m7-maintwentyfifth1.md` | RETRIED: 16 typed saved/next endpoints, field copies and nested separation tests; baseline retained, score 23259; 368-line saved-point form worsened score and lost 4 B |
| `func_80021B14` | `game_800203A8` | 433 | 433 | FUNCTIONAL | 32/1740 | `hard-m7-maintwentysecond1.md` | ELIGIBLE; NOT REACHED: no dedicated functest; shared handwritten Tile_faces body needs independent asm tests before probes |
| `func_8002235C` | `game_800203A8` | 460 | 460 | FUNCTIONAL | 32/1848 | `hard-m7-maintwentysecond1.md` | ELIGIBLE; NOT REACHED: no dedicated functest; shared handwritten Tile_faces body needs independent asm tests before probes |
| `func_800329D4` | `actor_anim` | 522 | 522 | FUNCTIONAL | 344/1996 | `hard-m7-maintwentyfourth1.md` | ELIGIBLE; NOT REACHED: after the tile-renderer test gap; large algorithm/helper rewrite |
| `func_8004BDC8` | `game_800485E4` | 2565 | 2565 | FUNCTIONAL | 2140/9532 | `hard-m7-lane6.md` | ELIGIBLE; NOT REACHED: after the tile-renderer test gap; large algorithm/helper rewrite |

## Retry notes

The frozen start figures stay in the table. End figures use the retained source with a current matching ELF; `80051F08`, `80052B04` and excluded `8005C2B8` changed only through linked-symbol normalization; `8002EA50` returns to its frozen figure with the final linked ELF. These are not source gains. Excluded functions receive measurements only, no edits. Scratch probes never replace the real callee signatures, change compiler flags, or enter the retained tree unless noted.

### Retained contact tail

`func_8004F44C` shares the call/store/return tail of its x-only and final x-move paths. The existing asm-model test remains. Score 933 -> 888, 57 -> 57 lines, 1156 -> 1136/1136 B. Sharing the z tail and broader typed-position forms was worse. It remains FUNCTIONAL.

### Formatter: instruction match, layout blocker

`func_8001FE38` advances the width cursor through the digit pointer and tests the following digit directly. The real four-argument `func_800207F8` prototype remains outside the function. Score 305 -> 5 in the contemporary control (the historical comment recorded 475), 73 -> 1 lines, 1344 -> 1348/1348 B. Its only differing line is a zero pad after the final jump table. The NFS permuter request `wr6dld1a` (`--time 30m --cores 4`) stopped at instruction score zero on its first iteration; no generated source was adopted.

A trial removal of the guard **failed** `make check`: C emits 0xCC bytes of rodata where the original has 0xD0, omitting the last table's four-byte tail padding and moving later sections. The guard was restored; the retained matching build passes. No alignment device, linker change, compiler change or new cut was used. D1 question for the dispatcher: should the compiler/linker layout policy provide this original jump-table tail padding? Until a setting/layout ruling, keep FUNCTIONAL. The existing formatter asm model and its mutation controls are retained.

### Map walker

`func_80020BB4` drops only the zero written to its local vector's `vy`. The real `Map_cell_cull` writes `pos->vy` in both the positive-tile and other branch before its `gte_lwc2` reads. The caller's setup was redundant, rather than an initialized value being removed from a read path. Lines 120 -> 118, score 2106 -> 1997, bytes 1712 -> 1708/1700. The existing independent map-walker test passes 2,108 checks.

### Scale/fade handler

`func_800477A0` now uses the real 0x48-byte effect record and its four-byte signed velocity/acceleration pair. Each mode updates motion and stores colour in its own branch, as the assembly does. Halfword sums cast the operands to `u16` before the signed field store, preserving modulo-halfword arithmetic. The matrix pointer is assigned when matrix setup begins. No callee ABI, dummy field, unused local, compiler flag or frame padding was introduced. Lines 261 -> 136, score 18210 -> 3970, bytes 680 -> 1072/1064. The original asm/literal model and four killed mutants remain; the final retained source passes 22,759 checks across 5,675 cases with all four mutation controls killed.

### Selected-pool dispatcher test

The new `func_8002F420` test was committed before its production probes. It checks 106 literal/boundary/random/alias cases, ordered service calls, callee mutations and full RAM/scratchpad snapshots against an independent table/assembly model. All 11 model mutants are killed. A production hand mutant changing the high-type filter from `>= 0x80` to `> 0x80` fails 22 of 11,591 checks; the restored production passes all 11,635 checks. The source stayed unchanged after its 20 retry forms lost to the baseline. Its service wrappers are fixture-gated and forward to the real callees outside the fixture.

### Next round, in measured order

The pass retried 31 of 35 eligible functions; 21 functions are excluded. Four eligible functions were not retried. Read-only scoping of the tile-renderer test gap did not produce a committed test or production probe. The first two need their own committed assembly-based tests before any source probes; both share the handwritten `Tile_faces` body. Their 32-byte forwarder measurements are real but do not measure the shared body. Earlier `static inline` experiments in `hard-m7-maintwentysecond1.md` measured 385/415 lines and 1732/1872 bytes; these are historical experiments, not this pass's retained figures.

| Function | Lines | Built/expected B | Next work |
|---|---:|---:|---|
| `func_80021B14` | 433 | 32/1740 | Independent full-memory/GTE/call model and literal cases first; then typed face/UV records and body structure |
| `func_8002235C` | 460 | 32/1848 | Same shared-family test and form, including subdivision callback ordering |
| `func_800329D4` | 522 | 344/1996 | Packed-frame/vector helper structure versus the original unrolled unpack |
| `func_8004BDC8` | 2565 | 2140/9532 | Original 86-entry switch versus the helper-based C; preserve contact call order |

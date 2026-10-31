# m7-mainbig5: large main FUNCTIONAL retries

Inventory frozen before source probes at merge `36c84acf2acb8b3e398caa0be21330213e64213f` on 2026-10-31. All 56 main FUNCTIONAL symbols with expected size **over** 1,000 bytes are included. Measurements use each source's `configure.unit_compiler` flags and `tools/diff.py FUNC --unit UNIT --nonmatching`; no compiler setting changes. Start/end columns are differing lines, bytes are built/expected. All forms remain FUNCTIONAL unless explicitly updated below.

`tools/dupes.py --list` finds only two pairs within main among these symbols: `80023EA8`/`80026B04` and `8002466C`/`8002626C`. No candidate has a copy in the active overlays. Renamed Moji symbols were checked at `80057FF8` and `80059E74`. The task's protected smaller/ASM symbols are outside this inventory and remain untouched.

Newest hard log means the newest committed hard-log change mentioning the symbol (`git log -1 -G FUNC -- docs/hard*.md`); a collateral inventory or setting measurement may be newer than its substantive retry. Exclusion reasons cite that substantive record. Prior rejected experiments alone do not exclude an otherwise device-free function. The approved -G0 cut of `8001FE38` is already in place; the D1 collateral rows for `80018BB8`/`8001BB4C` do not require a new setting.

## Complete inventory and initial ranking

| Function | Unit | Start | End | Form | Built/expected B | Newest hard log | Eligibility / remaining difference |
|---|---|---:|---:|---|---:|---|---|
| `func_8002DEEC` | `game_8002D004` | 6 | 6 | FUNCTIONAL | 1248/1252 | `hard-m7-lane6.md` | EXCLUDED: protected: task requires FUNCTIONAL |
| `func_80049C54` | `game_800485E4` | 17 | 17 | FUNCTIONAL | 1028/1036 | `hard-m7-mainsixteenth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80065384` | `game_80064060` | 19 | 19 | FUNCTIONAL | 1828/1828 | `hard-m7-mainuntried3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002466C` | `game_800203A8` | 21 | 21 | FUNCTIONAL | 1352/1344 | `hard-m7-mainbig3.md` | EXCLUDED: unwritten GTE vector padding; defined C initializes it (hard-m7-mainbig3) |
| `func_8002626C` | `game_800203A8` | 21 | 21 | FUNCTIONAL | 1352/1344 | `hard-m7-mainbig3.md` | EXCLUDED: same padding-bound form as 8002466C (hard-m7-mainbig3) |
| `func_80050400` | `game_800485E4` | 22 | 22 | FUNCTIONAL | 1016/1032 | `hard-m7-mainuntried3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8001456C` | `game_80014394` | 25 | 25 | FUNCTIONAL | 1360/1364 | `hard-m7-maintwelfth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80060618` | `game_8005ECE0` | 29 | 29 | FUNCTIONAL | 1256/1256 | `hard-m7-maintwentysecond1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800514FC` | `game_800485E4` | 45 | 45 | FUNCTIONAL | 1144/1140 | `hard-m7-mainfifth1.md` | EXCLUDED: real callee argument/alias form; historical one-argument PC-only form rejected (hard-m7-mainfifth1) |
| `func_8003AD14` | `game_80037534` | 49 | 49 | FUNCTIONAL | 1068/1068 | `hard-m7-mainfifth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8001AEF0` | `game_80017618` | 52 | 52 | FUNCTIONAL | 1028/1024 | `hard-m7-mainfourteenth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `Moji_cmd_CE_name_entry` | `game_800485E4` | 52 | 52 | FUNCTIONAL | 1320/1316 | `hard-m7-mainbig2.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8004F44C` | `game_800485E4` | 57 | 57 | FUNCTIONAL | 1156/1136 | `hard-m7-mainuntried3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80051F08` | `game_800485E4` | 66 | 66 | FUNCTIONAL | 1568/1568 | `hard-m7-maintwentythird1.md` | EXCLUDED: unused frame space needed for original frame (hard-m7-maintwentythird1) |
| `func_80046B34` | `game_80043F34` | 67 | 67 | FUNCTIONAL | 1032/1028 | `hard-m7-maintwentyfirst1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002EA50` | `game_8002D004` | 68 | 68 | FUNCTIONAL | 1096/1088 | `hard-m7-maintwentyfirst1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8001FE38` | `game_8001FE38` | 73 | 73 | FUNCTIONAL | 1344/1348 | `hard-m7-mainasm2.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002D50C` | `game_8002D004` | 78 | 78 | FUNCTIONAL | 1176/1172 | `hard-m7-mainthirteenth1.md` | EXCLUDED: unwritten vector halves and absolute/global setting gap (hard-m7-mainthirteenth1) |
| `func_8005ACA8` | `game_800485E4` | 78 | 78 | FUNCTIONAL | 1964/1964 | `hard-m7-lane6big16.md`, `hard-m7-lane6gap1.md` | EXCLUDED: absolute scalar versus real array at -G32; D1 gap (hard-m7-lane6gap1) |
| `func_80052B04` | `game_800485E4` | 79 | 79 | FUNCTIONAL | 1620/1620 | `hard-m7-mainuntried3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800497CC` | `game_800485E4` | 87 | 87 | FUNCTIONAL | 1120/1112 | `hard-m7-mainsixteenth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002F420` | `game_8002D004` | 93 | 93 | FUNCTIONAL | 1124/1124 | `hard-m7-maintwentythird1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8004441C` | `game_80043F34` | 110 | 110 | FUNCTIONAL | 1308/1296 | `hard-m7-mainfifteenth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80053B40` | `game_800485E4` | 110 | 110 | FUNCTIONAL | 1976/1980 | `hard-m7-swfixst1b.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8006430C` | `game_80064060` | 120 | 120 | FUNCTIONAL | 1056/1040 | `hard-m7-mainfifth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80020BB4` | `game_800203A8` | 120 | 120 | FUNCTIONAL | 1712/1700 | `hard-m7-mainfourth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800203A8` | `game_800203A8` | 131 | 131 | FUNCTIONAL | 1048/1104 | `hard-m7-mainsixth1.md` | EXCLUDED: absolute globals versus gp-relative/array form; D1 gap (hard-m7-mainsixth1) |
| `func_800289A0` | `game_800203A8` | 133 | 133 | FUNCTIONAL | 1076/1088 | `hard-m7-mainbig3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002A6E8` | `game_800203A8` | 137 | 137 | FUNCTIONAL | 1128/1152 | `hard-m7-maintwelfth1.md` | EXCLUDED: parked tag/link constants required by original allocation (hard-m7-lane6) |
| `func_80029608` | `game_800203A8` | 147 | 147 | FUNCTIONAL | 1052/1072 | `hard-m7-mainbig3.md` | EXCLUDED: constant-hoisting / GTE scheduling devices (hard-m7-lane6) |
| `func_8002EE90` | `game_8002D004` | 147 | 147 | FUNCTIONAL | 1304/1304 | `hard-m7-lane6gap1.md` | EXCLUDED: absolute scalar access versus real array; D1 gap (hard-m7-lane6gap1) |
| `func_8005C2B8` | `game_800485E4` | 154 | 154 | FUNCTIONAL | 1132/1128 | `hard-m7-mainfifth1.md` | EXCLUDED: absolute array access versus gp-relative scalar; D1 gap (hard-m7-mainfifth1) |
| `func_8005E144` | `game_800485E4` | 160 | 160 | FUNCTIONAL | 2228/2228 | `hard-m7-maintwentyfifth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80018BB8` | `game_80017618` | 162 | 162 | FUNCTIONAL | 1620/1624 | `hard-m7-d1lane1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8004B6AC` | `game_800485E4` | 168 | 168 | FUNCTIONAL | 1824/1820 | `hard-m7-lane6.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80034EB8` | `game_8003450C` | 173 | 173 | FUNCTIONAL | 1420/1444 | `hard-m7-maintwentysecond1.md` | EXCLUDED: unused SVECTOR frame local and early record walk (hard-m7-maintwentysecond1) |
| `func_80024F30` | `game_800203A8` | 176 | 176 | FUNCTIONAL | 2068/2072 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80023144` | `game_800203A8` | 179 | 179 | FUNCTIONAL | 1316/1320 | `hard-m7-lane6.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `Moji_cmd_E9_number_entry` | `game_800485E4` | 179 | 179 | FUNCTIONAL | 1832/1828 | `hard-m7-mainbig2.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80025900` | `game_800203A8` | 181 | 181 | FUNCTIONAL | 2416/2412 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80023EA8` | `game_800203A8` | 188 | 188 | FUNCTIONAL | 1992/1988 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80026B04` | `game_800203A8` | 199 | 199 | FUNCTIONAL | 2000/1988 | `hard-m7-mainbig3.md` | EXCLUDED: defined head-1 safety boundary differs from original invalid-pointer path (hard-m7-mainbig3) |
| `func_80038894` | `game_80037534` | 207 | 207 | FUNCTIONAL | 2628/2616 | `hard-m7-maintwentysecond1.md` | EXCLUDED: unwritten blend-vector word and real callee argument mismatch (hard-m7-maintwentysecond1) |
| `func_80050C2C` | `game_800485E4` | 228 | 228 | FUNCTIONAL | 2256/2256 | `hard-ptrorder.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800477A0` | `game_80047318` | 261 | 261 | FUNCTIONAL | 680/1064 | `hard-m7-mainbig3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8001BB4C` | `game_80017618` | 271 | 271 | FUNCTIONAL | 3232/3236 | `hard-m7-d1lane1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002C0C4` | `game_800203A8` | 279 | 279 | FUNCTIONAL | 1656/1744 | `hard-m7-maintwentyfourth1.md` | EXCLUDED: parked constants needed by original allocation (hard-m7-maintwentyfourth1) |
| `func_80029C18` | `game_800203A8` | 282 | 282 | FUNCTIONAL | 1480/1344 | `hard-m7-mainsixth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80022A94` | `game_800203A8` | 284 | 284 | FUNCTIONAL | 1500/1344 | `hard-m7-mainbig3.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002B644` | `game_800203A8` | 326 | 326 | FUNCTIONAL | 1728/1796 | `hard-m7-maintwentyfourth1.md` | EXCLUDED: parked constants needed by original allocation (hard-m7-maintwentyfourth1) |
| `func_8004A060` | `game_800485E4` | 343 | 343 | FUNCTIONAL | 3112/3116 | `hard.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800346AC` | `game_8003450C` | 368 | 368 | FUNCTIONAL | 2368/2060 | `hard-m7-maintwentyfifth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_80021B14` | `game_800203A8` | 433 | 433 | FUNCTIONAL | 32/1740 | `hard-m7-maintwentysecond1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8002235C` | `game_800203A8` | 460 | 460 | FUNCTIONAL | 32/1848 | `hard-m7-maintwentysecond1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_800329D4` | `actor_anim` | 522 | 522 | FUNCTIONAL | 344/1996 | `hard-m7-maintwentyfourth1.md` | ELIGIBLE; not reached; allocation/scheduling gap |
| `func_8004BDC8` | `game_800485E4` | 2565 | 2565 | FUNCTIONAL | 2140/9532 | `hard-m7-lane6.md` | ELIGIBLE; not reached; allocation/scheduling gap |

## Retry notes

Pending closest-first probes. Excluded functions receive measurements only, no edits.

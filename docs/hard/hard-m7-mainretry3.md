# m7-mainretry3 r1: main FUNCTIONAL inventory and closest-first retries (lane4)

Inventory measured before source changes on merge `881fb32731117d3bfa3f4d2826162ef4f2ced30a` (2026-10-31).
All 214 FUNCTIONAL functions across 27 main units were measured individually with
`tools/diff.py FUNC --unit UNIT --nonmatching`; all commands completed with a result.
Lines are the current tool's full differing-line count, including relocation-name differences;
bytes are the compiled C symbol / expected symbol, not an assembly file's extent.
Six zero-line bodies remain excluded: byte matching does not remove their recorded devices.

The newest direct function record below is selected by the last commit touching its hard document,
resolving current names against the expected main symbol address. Older rulings also appear in the
exclusion cell when they establish a blocker that the newer figure row does not repeat.
A mention in a recent round's "not reached" list is not treated as a retry.
`tools/dupes.py --list` completed: no inventory member has a reported family copy in the active
overlays st06/st0e/st19/st00/st17/st0a/st0b/st05/st08/st09/st13/st04/st1e/shl_0d/st0c/st0d/st10/st11
(including uncertain candidates). The two never-touch functions `func_80017618` and `func_80017668`
remain ASM and are not among the 214 FUNCTIONAL entries. No compiler settings or cuts are changed.

Pool: 80 eligible; 134 excluded. The starting ranking originally included `func_80030D30`; the per-function audit found its older unused-frame-slot ruling (`hard-m7-maintenth1.md:14`), so it is excluded before a retry. Ties use main address.

| Function | Unit | Start lines | C / expected B | Newest direct hard record | Eligibility / reason |
|---|---|---:|---:|---|---|
| `func_80011C90` | `main/game` | 59 | 620 / 628 | `hard.md:588` | excluded: D1: volatile frame count needs unadopted finer -G0 cut (docs/hard.md:454-501) |
| `Frame_vsync_cb` | `main/game` | 7 | 36 / 40 | `hard.md:454` | excluded: D1: volatile frame count needs unadopted finer -G0 cut (docs/hard.md:454-501) |
| `func_80012BC4` | `main/game` | 39 | 180 / 188 | `hard.md:592` | eligible |
| `func_800131FC` | `main/game` | 7 | 112 / 112 | `hard-m7-devsweep1.md:49` | excluded: recent retry: hard-m7-mainretry1.md:7; recorded device: docs/hard/hard-m7-devsweep1.md:49 |
| `func_800133D8` | `main/game` | 9 | 52 / 64 | `hard.md:555` | excluded: D1: boot-rung file boundary / device-only scheduling form (docs/hard.md:559-570) |
| `Title_toggle_stage` | `main/game` | 10 | 100 / 100 | `hard-m7-mainsixteenth1.md:8` | excluded: D1: boot-rung file boundary / device-only scheduling form (docs/hard.md:559-570) |
| `func_800137D4` | `main/game` | 28 | 184 / 188 | `hard-m7-mainninth1.md:10` | eligible |
| `Title_menu_tabs_draw` | `main/game_80014394` | 25 | 1360 / 1364 | `hard-m7-maintwelfth1.md:13` | excluded: over 1,000 B |
| `func_80015DB4` | `main/game_800155A4` | 37 | 312 / 308 | `hard-m7-mainninth1.md:12` | eligible |
| `func_80016E90` | `main/game_800155A4` | 74 | 328 / 324 | `hard-m7-mainleast1.md:14` | excluded: recent retry: hard-m7-mainleast1.md:14 |
| `func_800175D8` | `main/game_800155A4` | 6 | 8 / 32 | `hard.md:203` | excluded: machine-state stack-switch stubs: native no-op; matching requires register-pinning devices (docs/hard.md:143-157,203-217) |
| `func_800175FC` | `main/game_800155A4` | 4 | 8 / 24 | `hard.md:143` | excluded: machine-state stack-switch stubs: native no-op; matching requires register-pinning devices (docs/hard.md:143-157,203-217) |
| `func_800176A4` | `main/game_80017618` | 18 | 80 / 56 | `hard.md:225` | excluded: recent retry: hard-m7-mainretry2.md:13 |
| `func_800176DC` | `main/game_80017618` | 28 | 116 / 88 | `hard.md:242` | eligible |
| `func_80017734` | `main/game_80017618` | 38 | 120 / 152 | `hard-m7-mainretry2.md:14` | excluded: recent retry: hard-m7-mainretry2.md:14 |
| `func_800177CC` | `main/game_80017618` | 4 | 28 / 20 | `hard.md:107` | eligible |
| `func_800177E0` | `main/game_80017618` | 4 | 32 / 24 | `hard.md:476` | eligible |
| `func_800177F8` | `main/game_80017618` | 4 | 40 / 40 | `hard-m7-mainbig4.md:12` | eligible |
| `func_8001782C` | `main/game_80017618` | 8 | 52 / 52 | `hard-m7-mainnineteenth1.md:10` | eligible |
| `func_80017B24` | `main/game_80017618` | 27 | 260 / 268 | `hard.md:615` | excluded: recent retry: hard-m7-mainretry1.md:8 |
| `func_80018BB8` | `main/game_80017618` | 162 | 1620 / 1624 | `hard.md:619` | excluded: over 1,000 B |
| `func_80019210` | `main/game_80017618` | 39 | 692 / 692 | `hard-m7-mainninth2.md:10` | excluded: device-bound: parked constant / tail scheduling local (docs/hard/hard-m7-mainninth2.md:10) |
| `func_80019DE0` | `main/game_80017618` | 44 | 436 / 436 | `hard.md:616` | excluded: device-bound: parked constant (docs/hard/hard-m7-mainthird1.md:10) |
| `func_8001A6DC` | `main/game_80017618` | 11 | 96 / 104 | `hard-m7-mainleast1.md:10` | excluded: recent retry: hard-m7-mainleast1.md:10 |
| `func_8001A968` | `main/game_80017618` | 38 | 288 / 292 | `hard-m7-mainsecond4.md:9` | eligible |
| `func_8001AA8C` | `main/game_80017618` | 25 | 436 / 460 | `hard-m7-mainbig4.md:29` | eligible |
| `func_8001AEF0` | `main/game_80017618` | 52 | 1028 / 1024 | `hard-m7-mainfourteenth1.md:10` | excluded: over 1,000 B |
| `func_8001B33C` | `main/game_80017618` | 9 | 168 / 168 | `hard-m7-functd7.md:32` | excluded: device-bound: empty do wrapper or parked -1 (docs/hard/hard-m7-mainsixteenth1.md:9) |
| `func_8001B89C` | `main/game_80017618` | 93 | 676 / 688 | `hard.md:258` | eligible |
| `func_8001BB4C` | `main/game_80017618` | 271 | 3232 / 3236 | `hard.md:386` | excluded: over 1,000 B |
| `Cd_supervise` | `main/game_80017618` | 28 | 340 / 336 | `hard-m7-d1lane1.md:24` | excluded: D1: scalar request-state flag / forbidden scalar-array extern workaround (docs/hard/hard-m7-d1lane1.md:24-37) |
| `Cd_enqueue_4_id` | `main/game_80017618` | 11 | 188 / 188 | `hard-m7-devsweep2.md:310` | excluded: recorded device: docs/hard/hard-m7-devsweep2.md:310 |
| `func_8001DA8C` | `main/game_80017618` | 50 | 584 / 580 | `hard-m7-functd7.md:43` | eligible |
| `func_8001DD88` | `main/game_8001DD88` | 15 | 56 / 56 | `hard-m7-mainbig4.md:10` | excluded: D1: absolute stream-word accesses versus small-data selection (docs/hard/hard-m7-mainbig4.md:10) |
| `func_8001E4C4` | `main/game_8001DDE4` | 6 | 140 / 140 | `hard-m7-swfix21.md:62` | eligible |
| `func_8001E550` | `main/game_8001DDE4` | 63 | 364 / 368 | `hard-m7-mainsecond4.md:13` | excluded: UB: never-assigned local read (docs/hard/hard-m7-mainsecond4.md:13; docs/hard/hard-m7-functd7.md:35) |
| `func_8001E968` | `main/game_8001DDE4` | 26 | 384 / 384 | `hard-m7-mainninth1.md:14` | excluded: device-bound: nested empty do wrappers (docs/hard/hard-m7-mainninth1.md:14) |
| `func_8001FE38` | `main/game_8001FE38` | 73 | 1344 / 1348 | `hard-ptrorder.md:170` | excluded: over 1,000 B |
| `Debug_draw_text` | `main/game_800203A8` | 131 | 1048 / 1104 | `hard-m7-mainsixth1.md:12` | excluded: over 1,000 B |
| `Map_window_draw` | `main/game_800203A8` | 10 | 356 / 360 | `hard-m7-mainfourth1.md:9` | eligible |
| `func_80020BB4` | `main/game_800203A8` | 120 | 1712 / 1700 | `hard-m7-mainfourth1.md:10` | excluded: over 1,000 B |
| `func_8002196C` | `main/game_800203A8` | 24 | 420 / 424 | `hard-m7-mainninth1.md:15` | excluded: UB: uninitialized GTE input stack word(s) (docs/hard/hard-m7-mainninth1.md:15; docs/hard/hard-m7-mainfourth1.md:11) |
| `func_80021B14` | `main/game_800203A8` | 433 | 32 / 1740 | `hard-m7-maintwentysecond1.md:7` | excluded: over 1,000 B |
| `func_800221E0` | `main/game_800203A8` | 11 | 380 / 380 | `hard-m7-mainfourth1.md:11` | excluded: UB: uninitialized GTE input stack word(s) (docs/hard/hard-m7-mainninth1.md:15; docs/hard/hard-m7-mainfourth1.md:11) |
| `func_8002235C` | `main/game_800203A8` | 460 | 32 / 1848 | `hard-m7-maintwentysecond1.md:7` | excluded: over 1,000 B |
| `func_80022A94` | `main/game_800203A8` | 284 | 1500 / 1344 | `hard-m7-mainsixth1.md:13` | excluded: over 1,000 B |
| `func_80023144` | `main/game_800203A8` | 179 | 1316 / 1320 | `hard-m7-lane6.md:173` | excluded: over 1,000 B |
| `func_800238B4` | `main/game_800203A8` | 149 | 872 / 852 | `hard-m7-mainuntried2.md:20` | eligible |
| `func_80023EA8` | `main/game_800203A8` | 188 | 1992 / 1988 | `hard-m7-mainbig3.md:54` | excluded: over 1,000 B |
| `func_8002466C` | `main/game_800203A8` | 21 | 1352 / 1344 | `hard-m7-farmhits26.md:35` | excluded: over 1,000 B |
| `func_80024BAC` | `main/game_800203A8` | 101 | 32 / 416 | `hard-m7-farmhits26.md:9` | eligible |
| `func_80024F30` | `main/game_800203A8` | 176 | 2068 / 2072 | `hard-m7-mainbig3.md:55` | excluded: over 1,000 B |
| `func_80025900` | `main/game_800203A8` | 181 | 2416 / 2412 | `hard-m7-mainbig3.md:56` | excluded: over 1,000 B; recent retry: hard-m7-maintwentyfifth1.md:10 |
| `func_8002626C` | `main/game_800203A8` | 21 | 1352 / 1344 | `hard-m7-mainbig3.md:16` | excluded: over 1,000 B |
| `func_800267AC` | `main/game_800203A8` | 22 | 416 / 416 | `hard-m7-mainfourth1.md:12` | eligible |
| `func_80026B04` | `main/game_800203A8` | 199 | 2000 / 1988 | `hard-m7-mainbig3.md:15` | excluded: over 1,000 B |
| `func_800272D0` | `main/game_800203A8` | 212 | 952 / 936 | `hard-m7-mainbig4.md:27` | eligible |
| `func_80027678` | `main/game_800203A8` | 70 | 476 / 500 | `hard-m7-mainuntried2.md:13` | eligible |
| `func_8002786C` | `main/game_800203A8` | 38 | 884 / 884 | `hard.md:679` | excluded: device-bound: extra frame needs unused pad (docs/hard/hard-m7-mainninth2.md:14) |
| `func_80027BE0` | `main/game_800203A8` | 80 | 408 / 436 | `hard.md:673` | eligible |
| `func_80027D94` | `main/game_800203A8` | 75 | 472 / 484 | `hard.md:676` | eligible |
| `func_80027F78` | `main/game_800203A8` | 118 | 864 / 932 | `hard.md:666` | eligible |
| `func_800289A0` | `main/game_800203A8` | 133 | 1076 / 1088 | `hard-m7-mainbig3.md:17` | excluded: over 1,000 B |
| `func_80028DE0` | `main/game_800203A8` | 79 | 364 / 432 | `hard-m7-farmhits26.md:8` | excluded: device-bound: empty do wrapper / literal integer pointer (docs/hard/hard-m7-farmhits26.md:8) |
| `func_80029608` | `main/game_800203A8` | 147 | 1052 / 1072 | `hard-m7-mainsixth1.md:10` | excluded: over 1,000 B |
| `func_80029C18` | `main/game_800203A8` | 282 | 1480 / 1344 | `hard-m7-mainsixth1.md:15` | excluded: over 1,000 B |
| `func_8002A6E8` | `main/game_800203A8` | 137 | 1128 / 1152 | `hard-m7-mainsixth1.md:11` | excluded: over 1,000 B |
| `func_8002AEE4` | `main/game_800203A8` | 251 | 600 / 996 | `hard-m7-mainbig4.md:28` | eligible |
| `func_8002B644` | `main/game_800203A8` | 326 | 1728 / 1796 | `hard-m7-maintwentyfourth1.md:5` | excluded: over 1,000 B |
| `func_8002C0C4` | `main/game_800203A8` | 279 | 1656 / 1744 | `hard-m7-maintwentyfourth1.md:6` | excluded: over 1,000 B |
| `func_8002C794` | `main/game_8002C794` | 64 | 304 / 312 | `hard.md:658` | eligible |
| `func_8002C8CC` | `main/game_8002C794` | 47 | 320 / 324 | `hard.md:663` | eligible |
| `func_8002CB18` | `main/game_8002C794` | 18 | 196 / 196 | `hard.md:663` | eligible |
| `Shadow_draw_queued_quad` | `main/game_8002C794` | 7 | 984 / 968 | `hard-m7-mainninth2.md:15` | excluded: UB: four uninitialized GTE inputs (docs/hard/hard-m7-mainninth2.md:15) |
| `func_8002D320` | `main/game_8002D004` | 44 | 232 / 228 | `hard-m7-swfix26.md:42` | eligible |
| `func_8002D464` | `main/game_8002D004` | 8 | 84 / 84 | `hard-ptrorder.md:555` | excluded: device-bound: never-false branch (docs/hard-ptrorder.md:555) |
| `func_8002D4B8` | `main/game_8002D004` | 8 | 84 / 84 | `hard-m7-functd7.md:28` | excluded: D1: honest array / scalar extern addressing wall (docs/hard/hard-m7-functd7.md:28,31) |
| `func_8002D50C` | `main/game_8002D004` | 78 | 1176 / 1172 | `hard-m7-mainthirteenth1.md:14` | excluded: over 1,000 B |
| `func_8002D9A0` | `main/game_8002D004` | 125 | 824 / 740 | `hard-m7-mainbig4.md:26` | eligible |
| `func_8002DD1C` | `main/game_8002D004` | 0 | 76 / 76 | `hard-m7-devsweep2.md:314` | excluded: recent retry: hard-m7-mainnear1.md:9; recorded device: docs/hard/hard-m7-devsweep2.md:314 |
| `func_8002DEEC` | `main/game_8002D004` | 6 | 1248 / 1252 | `hard-m7-lane6.md:282` | excluded: over 1,000 B |
| `func_8002E3D0` | `main/game_8002D004` | 214 | 980 / 984 | `hard-m7-mainasm3.md:10` | eligible |
| `func_8002E7A8` | `main/game_8002D004` | 161 | 412 / 680 | `hard-m7-mainasm3.md:9` | eligible |
| `func_8002EA50` | `main/game_8002D004` | 68 | 1096 / 1088 | `hard-m7-functd7.md:44` | excluded: over 1,000 B |
| `func_8002EE90` | `main/game_8002D004` | 147 | 1304 / 1304 | `hard-m7-lane6.md:16` | excluded: over 1,000 B |
| `func_8002F420` | `main/game_8002D004` | 93 | 1124 / 1124 | `hard-m7-functd7.md:45` | excluded: over 1,000 B |
| `func_8002FA38` | `main/game_8002D004` | 28 | 448 / 444 | `hard-m7-maineighth1.md:13` | eligible |
| `func_80030D30` | `main/game_8002D004` | 68 | 412 / 440 | `hard-m7-mainbig4.md:22` | excluded: recorded device-bound unused frame local (`hard-m7-maintenth1.md:14`); found in per-function audit |
| `func_800316BC` | `main/game_80031618` | 26 | 124 / 120 | `hard-m7-mainretry1.md:12` | excluded: recent retry: hard-m7-mainretry1.md:12 |
| `func_80031734` | `main/game_80031618` | 27 | 124 / 120 | `hard-m7-functd7.md:31` | excluded: D1: honest array / scalar extern addressing wall (docs/hard/hard-m7-functd7.md:28,31) |
| `func_80031AA4` | `main/game_80031618` | 53 | 328 / 328 | `hard.md:603` | excluded: recent retry: hard-m7-mainretry1.md:11 |
| `Bearing_step_toward_angle` | `main/game_80031618` | 9 | 112 / 112 | `hard-m7-mainseventeenth1.md:12` | excluded: recent retry: hard-m7-mainnear1.md:31 |
| `func_80031F84` | `main/game_80031618` | 13 | 308 / 308 | `hard-m7-functd7.md:35` | excluded: UB: never-assigned local read (docs/hard/hard-m7-mainsecond4.md:13; docs/hard/hard-m7-functd7.md:35) |
| `func_800329D4` | `main/actor_anim` | 522 | 344 / 1996 | `hard.md:645` | excluded: over 1,000 B |
| `Actor_bone_pose_build` | `main/actor_anim` | 0 | 512 / 512 | `hard-m7-devsweep2.md:79` | excluded: recorded device: docs/hard/hard-m7-devsweep2.md:79 |
| `func_80033F04` | `main/actor_anim` | 108 | 780 / 696 | `hard-ptrorder.md:690` | excluded: device/D1: one-member scalar view for absolute extern access (docs/hard/hard-m7-mainsecond4.md:12) |
| `func_8003450C` | `main/game_8003450C` | 51 | 416 / 416 | `hard-m7-mainthird1.md:9` | excluded: recent retry: hard-m7-maintwentyfifth1.md:11 |
| `func_800346AC` | `main/game_8003450C` | 368 | 2368 / 2060 | `hard-m7-maintwentyfifth1.md:11` | excluded: over 1,000 B; recent retry: hard-m7-maintwentyfifth1.md:11 |
| `func_80034EB8` | `main/game_8003450C` | 173 | 1420 / 1444 | `hard-m7-maintwentysecond1.md:6` | excluded: over 1,000 B |
| `func_80035508` | `main/game_8003545C` | 0 | 232 / 232 | `hard-m7-mainnineteenth1.md:12` | excluded: device-bound: unused pad word (zero lines is not a legal MATCH) (docs/hard/hard-m7-mainnineteenth1.md:12) |
| `func_80035724` | `main/game_8003545C` | 17 | 432 / 452 | `hard-ptrorder.md:684` | excluded: device-bound: unused pad array (docs/hard/hard-m7-mainsecond4.md:11) |
| `func_80035C90` | `main/game_800358F0` | 226 | 584 / 988 | `hard-m7-mainbig4.md:23` | excluded: device-bound: unused 0x30-byte frame area (docs/hard/hard-m7-maintwelfth1.md:10) |
| `func_8003606C` | `main/game_800358F0` | 138 | 212 / 552 | `hard-m7-mainuntried1.md:12` | eligible |
| `func_80036C50` | `main/game_800358F0` | 11 | 240 / 240 | `hard-m7-devsweep1.md:51` | excluded: recent retry: hard-m7-mainretry2.md:15; recorded device: docs/hard/hard-m7-devsweep1.md:51 |
| `func_80037440` | `main/game_800358F0` | 44 | 240 / 244 | `hard-m7-functd7.md:33` | excluded: recent retry: hard-m7-mainretry2.md:17 |
| `func_80037CD8` | `main/game_80037534` | 0 | 648 / 648 | `hard-m7-devsweep2.md:81` | excluded: recent retry: hard-m7-mainnear1.md:10; recorded device: docs/hard/hard-m7-devsweep2.md:81 |
| `func_80037FB4` | `main/game_80037534` | 147 | 876 / 880 | `hard-m7-mainuntried3.md:13` | eligible |
| `func_80038370` | `main/game_80037534` | None | 308 / 308 | `hard-m7-devsweep2.md:82` | excluded: recorded device: docs/hard/hard-m7-devsweep2.md:82 |
| `func_80038648` | `main/game_80037534` | 83 | 628 / 588 | `hard-m7-farmhits26.md:10` | excluded: device-bound: scalar asm alias for array (docs/hard/hard-m7-farmhits26.md:10) |
| `func_80038894` | `main/game_80037534` | 207 | 2628 / 2616 | `hard-m7-maintwentysecond1.md:8` | excluded: over 1,000 B |
| `func_800394AC` | `main/game_80037534` | 71 | 316 / 316 | `hard-m7-maineighth1.md:9` | eligible |
| `func_80039630` | `main/game_80037534` | 89 | 440 / 440 | `hard-m7-maineighth1.md:12` | eligible |
| `func_80039A60` | `main/game_80037534` | 70 | 256 / 288 | `hard-m7-mainsecond1.md:15` | excluded: D1: switch-table alignment / section layout unresolved (docs/hard/hard-m7-swfix24.md:80) |
| `func_80039B80` | `main/game_80037534` | None | 36 / 36 | `hard-m7-devsweep1.md:52` | excluded: recorded device: docs/hard/hard-m7-devsweep1.md:52 |
| `func_80039E50` | `main/game_80037534` | 23 | 348 / 348 | `hard-m7-mainninth1.md:13` | excluded: recent retry: hard-m7-mainnear1.md:11 |
| `Camera_move_start_scene_hold` | `main/game_80037534` | 5 | 80 / 80 | `hard-m7-devsweep1.md:53` | excluded: recorded device: docs/hard/hard-m7-devsweep1.md:53 |
| `func_8003A264` | `main/game_80037534` | 78 | 332 / 336 | `hard-m7-mainbig4.md:20` | eligible |
| `Light_stage_models` | `main/game_80037534` | 71 | 536 / 524 | `hard-m7-mainuntried2.md:15` | eligible |
| `Light_fixed_models` | `main/game_80037534` | 34 | 464 / 468 | `hard-ptrorder.md:753` | eligible |
| `func_8003A918` | `main/game_80037534` | 136 | 724 / 780 | `hard-m7-mainuntried2.md:17` | eligible |
| `func_8003AD14` | `main/game_80037534` | 49 | 1068 / 1068 | `hard-m7-lane6.md:203` | excluded: over 1,000 B |
| `Stage_choice_increment` | `main/game_80037534` | 21 | 132 / 132 | `hard-m7-mainbig4.md:16` | eligible |
| `Stage_choice_set` | `main/game_80037534` | 10 | 116 / 116 | `hard-m7-functd7.md:29` | excluded: device-bound: negated index (docs/hard/hard-m7-functd7.md:29) |
| `Stage_choice_setup` | `main/game_8003B5B4` | 43 | 764 / 764 | `hard.md:731` | eligible |
| `Actor_stage_reset` | `main/game_8003BE40` | 5 | 528 / 528 | `hard-m7-mainsecond1.md:20` | eligible |
| `func_8003EEC0` | `main/game_8003BE40` | 6 | 712 / 712 | `hard-m7-maintwentythird1.md:9` | eligible |
| `func_80040818` | `main/game_8003BE40` | 125 | 760 / 724 | `hard.md:716` | eligible |
| `Actor_seek_target` | `main/game_8003BE40` | 56 | 788 / 788 | `hard-m7-mainninth2.md:12` | excluded: device-bound: extra cursor / parked 3 for register assignment (docs/hard/hard-m7-mainninth2.md:12) |
| `func_800414F0` | `main/game_8003BE40` | 39 | 596 / 604 | `hard-ptrorder.md:66` | eligible |
| `func_80042094` | `main/game_8003BE40` | 29 | 184 / 192 | `hard-m7-mainninth1.md:11` | eligible |
| `func_800433FC` | `main/game_800426F8` | 0 | 244 / 244 | `hard-m7-devsweep2.md:83` | excluded: recent retry: hard-m7-mainretry2.md:18; recorded device: docs/hard/hard-m7-devsweep2.md:83 |
| `func_800441CC` | `main/game_80043F34` | 70 | 560 / 592 | `hard.md:698` | eligible |
| `func_8004441C` | `main/game_80043F34` | 110 | 1308 / 1296 | `hard.md:703` | excluded: over 1,000 B |
| `StgFx_spray` | `main/game_80043F34` | 29 | 764 / 764 | `hard-m7-mainbig2.md:11` | eligible |
| `func_80045FE4` | `main/game_80043F34` | 2 | 36 / 36 | `hard-m7-mainbig4.md:13` | excluded: device-bound: redundant branch needed for dead result copy (docs/hard/hard-m7-mainbig4.md:13) |
| `func_80046008` | `main/game_80043F34` | 2 | 36 / 36 | `hard-m7-mainbig4.md:13` | excluded: device-bound: redundant branch needed for dead result copy (docs/hard/hard-m7-mainbig4.md:13) |
| `Stage_effect_pickup_test` | `main/game_80043F34` | 24 | 296 / 296 | `hard-m7-mainnineteenth1.md:13` | excluded: recent retry: hard-m7-mainnear1.md:30 |
| `func_80046B34` | `main/game_80043F34` | 67 | 1032 / 1028 | `hard-m7-maintwentyfirst1.md:9` | excluded: over 1,000 B |
| `StgFx_refill_spray_entries` | `main/game_80043F34` | 131 | 208 / 528 | `hard-m7-functd7.md:41` | excluded: D1: -G boundary (docs/hard/hard-m7-functd7.md:41) |
| `func_80047354` | `main/game_80047318` | 204 | 668 / 848 | `hard-m7-mainbig4.md:24` | eligible |
| `func_800477A0` | `main/game_80047318` | 261 | 680 / 1064 | `hard-m7-mainbig3.md:18` | excluded: over 1,000 B |
| `Effect_draw_radial_lines` | `main/game_80047318` | 128 | 860 / 928 | `hard-m7-mainbig4.md:25` | eligible |
| `func_80048EA4` | `main/game_800485E4` | 87 | 940 / 872 | `hard-m7-maintwentyfirst1.md:8` | eligible |
| `func_8004920C` | `main/game_800485E4` | 84 | 596 / 572 | `hard.md:691` | eligible |
| `func_80049470` | `main/game_800485E4` | 116 | 780 / 764 | `hard-m7-maintwentyfirst1.md:7` | eligible |
| `func_800497CC` | `main/game_800485E4` | 87 | 1120 / 1112 | `hard.md:716` | excluded: over 1,000 B |
| `func_80049C54` | `main/game_800485E4` | 17 | 1028 / 1036 | `hard-m7-mainsixteenth1.md:10` | excluded: over 1,000 B |
| `func_8004A060` | `main/game_800485E4` | 343 | 3112 / 3116 | `hard-m7-lane6.md:95` | excluded: over 1,000 B |
| `func_8004AC8C` | `main/game_800485E4` | 31 | 500 / 508 | `hard-ptrorder.md:57` | eligible |
| `func_8004AF28` | `main/game_800485E4` | 99 | 720 / 696 | `hard.md:686` | eligible |
| `Map_cells_around_point` | `main/game_800485E4` | 48 | 488 / 480 | `hard-m7-functd7.md:39` | eligible |
| `func_8004B414` | `main/game_800485E4` | 24 | 408 / 440 | `hard-m7-functd7.md:37` | excluded: device-bound: volatile first read (docs/hard/hard-m7-functd7.md:37) |
| `func_8004B6AC` | `main/game_800485E4` | 168 | 1824 / 1820 | `hard-m7-lane6.md:79` | excluded: over 1,000 B |
| `func_8004BDC8` | `main/game_800485E4` | 2565 | 2140 / 9532 | `hard-m7-lane6.md:8` | excluded: over 1,000 B |
| `func_8004E490` | `main/game_800485E4` | 67 | 704 / 704 | `hard-m7-mainfourth1.md:14` | eligible |
| `func_8004E750` | `main/game_800485E4` | 71 | 704 / 704 | `hard-m7-mainfourth1.md:15` | eligible |
| `func_8004EA10` | `main/game_800485E4` | 134 | 660 / 704 | `hard-m7-mainseventh1.md:17` | eligible |
| `func_8004ECD0` | `main/game_800485E4` | 77 | 704 / 704 | `hard-m7-mainfourth1.md:16` | eligible |
| `func_8004EF90` | `main/game_800485E4` | 97 | 412 / 448 | `hard-m7-mainthird1.md:12` | eligible |
| `func_8004F150` | `main/game_800485E4` | 152 | 736 / 764 | `hard-m7-mainthird1.md:16` | eligible |
| `func_8004F44C` | `main/game_800485E4` | 57 | 1156 / 1136 | `hard-m7-mainuntried3.md:16` | excluded: over 1,000 B |
| `func_8004FF14` | `main/game_800485E4` | 120 | 768 / 724 | `hard-m7-mainthird1.md:15` | eligible |
| `func_800501E8` | `main/game_800485E4` | 92 | 532 / 536 | `hard-m7-mainthird1.md:14` | eligible |
| `func_80050400` | `main/game_800485E4` | 22 | 1016 / 1032 | `hard-m7-mainuntried3.md:15` | excluded: over 1,000 B |
| `func_80050C2C` | `main/game_800485E4` | 228 | 2256 / 2256 | `hard-m7-lane6.md:94` | excluded: over 1,000 B |
| `func_800514FC` | `main/game_800485E4` | 45 | 1144 / 1140 | `hard-m7-lane6.md:98` | excluded: over 1,000 B |
| `func_80051BE4` | `main/game_800485E4` | 162 | 700 / 804 | `hard-m7-mainuntried2.md:19` | eligible |
| `func_80051F08` | `main/game_800485E4` | 66 | 1568 / 1568 | `hard-m7-maintwentythird1.md:12` | excluded: over 1,000 B |
| `Contact_move_target` | `main/game_800485E4` | 5 | 404 / 404 | `hard-m7-devsweep2.md:86` | excluded: recorded device: docs/hard/hard-m7-devsweep2.md:86 |
| `func_80052B04` | `main/game_800485E4` | 79 | 1620 / 1620 | `hard-m7-mainuntried3.md:17` | excluded: over 1,000 B |
| `Contact_carry_position` | `main/game_800485E4` | 0 | 464 / 464 | `hard-m7-devsweep1.md:54` | excluded: recorded device: docs/hard/hard-m7-devsweep1.md:54 |
| `Moji_start_slot_message` | `main/game_800485E4` | 22 | 476 / 476 | `hard-ptrorder.md:106` | excluded: recent retry: hard-m7-mainnear1.md:29 |
| `func_80053B40` | `main/game_800485E4` | 110 | 1976 / 1980 | `hard-m7-mainfifteenth1.md:10` | excluded: over 1,000 B |
| `Moji_cmd_87_wait_color` | `main/game_800485E4` | 20 | 204 / 204 | `hard-m7-mainnineteenth1.md:11` | excluded: recent retry: hard-m7-mainleast1.md:11 |
| `Moji_cmd_A5_aim_camera` | `main/game_800485E4` | 24 | 528 / 528 | `hard-m7-devsweep2.md:316` | excluded: recorded device: docs/hard/hard-m7-devsweep2.md:316 |
| `Moji_cmd_B8_answer_list_build` | `main/game_800485E4` | 74 | 928 / 928 | `hard-m7-mainbig2.md:8` | eligible |
| `func_80057A24` | `main/game_800485E4` | 11 | 120 / 112 | `hard-m7-mainbig4.md:15` | excluded: device-bound: parked constant / single-use pointer across call (docs/hard/hard-m7-mainbig4.md:15) |
| `Moji_cmd_CE_name_entry` | `main/game_800485E4` | 52 | 1320 / 1316 | `hard-m7-mainbig2.md:9` | excluded: over 1,000 B |
| `func_80058F18` | `main/game_800485E4` | 25 | 988 / 996 | `hard-ptrorder.md:486` | eligible |
| `func_800598C8` | `main/game_800485E4` | 35 | 628 / 636 | `hard-m7-maintwentythird1.md:10` | eligible |
| `Moji_cmd_E9_number_entry` | `main/game_800485E4` | 179 | 1832 / 1828 | `hard-m7-mainbig2.md:10` | excluded: over 1,000 B |
| `Moji_cmd_EC_swap_answers` | `main/game_800485E4` | 16 | 548 / 548 | `hard-m7-farmhits26.md:22` | excluded: recent retry: hard-m7-mainnear1.md:35 |
| `func_8005AB78` | `main/game_800485E4` | 46 | 300 / 304 | `hard-ptrorder.md:115` | eligible |
| `func_8005ACA8` | `main/game_800485E4` | 78 | 1964 / 1964 | `hard-ptrorder.md:163` | excluded: over 1,000 B |
| `func_8005B5D8` | `main/game_800485E4` | 6 | 648 / 644 | `hard-m7-farmhits26.md:23` | excluded: recent retry: hard-m7-mainnear1.md:34 |
| `func_8005B85C` | `main/game_800485E4` | 24 | 296 / 304 | `hard-m7-mainretry1.md:10` | excluded: recent retry: hard-m7-mainretry1.md:10 |
| `func_8005BCE4` | `main/game_800485E4` | 77 | 576 / 556 | `hard-ptrorder.md:159` | eligible |
| `Moji_write_number` | `main/game_800485E4` | 8 | 176 / 176 | `hard-m7-mainsecond1.md:12` | excluded: device-bound: parked constant 1 (docs/hard/hard-m7-mainsecond1.md:12) |
| `func_8005BFC0` | `main/game_800485E4` | 48 | 296 / 292 | `hard-m7-mainbig4.md:19` | eligible |
| `func_8005C2B8` | `main/game_800485E4` | 154 | 1132 / 1128 | `hard-m7-lane6.md:47` | excluded: over 1,000 B |
| `Hud_draw_life_gauge` | `main/game_800485E4` | 27 | 824 / 824 | `hard-m7-mainninth2.md:13` | excluded: device-bound: unset local / early reset solely for delay slot (docs/hard/hard-m7-mainninth2.md:13) |
| `func_8005CCF4` | `main/game_800485E4` | 66 | 504 / 520 | `hard-m7-functd7.md:38` | eligible |
| `func_8005D6E8` | `main/game_800485E4` | 48 | 124 / 216 | `hard-m7-mainbig4.md:17` | excluded: device-bound: unused frame / artificial byte-offset form (docs/hard/hard-m7-maintenth1.md:11) |
| `func_8005DE28` | `main/game_800485E4` | 47 | 276 / 276 | `hard-m7-mainleast1.md:13` | excluded: recent retry: hard-m7-mainleast1.md:13 |
| `func_8005E144` | `main/game_800485E4` | 160 | 2228 / 2228 | `hard-m7-functd7.md:46` | excluded: over 1,000 B; recent retry: hard-m7-maintwentyfifth1.md:9 |
| `func_80060618` | `main/game_8005ECE0` | 29 | 1256 / 1256 | `hard-m7-maintwentysecond1.md:5` | excluded: over 1,000 B |
| `func_80061A2C` | `main/game_8005ECE0` | 111 | 528 / 548 | `hard-ptrorder.md:439` | eligible |
| `func_80061C50` | `main/game_8005ECE0` | 96 | 412 / 444 | `hard-m7-functd7.md:40` | eligible |
| `func_80061E0C` | `main/game_8005ECE0` | 99 | 596 / 540 | `hard-m7-mainsecond2.md:16` | eligible |
| `func_80062028` | `main/game_8005ECE0` | 60 | 252 / 240 | `hard-m7-mainretry2.md:16` | excluded: recent retry: hard-m7-mainretry2.md:16 |
| `func_80062118` | `main/game_8005ECE0` | 57 | 340 / 356 | `hard-m7-mainasm3.md:8` | eligible |
| `func_8006227C` | `main/game_8005ECE0` | 55 | 248 / 236 | `hard-m7-mainbig4.md:18` | eligible |
| `Island_map_marker_draw` | `main/game_8006259C` | 52 | 352 / 352 | `hard-m7-mainfourth1.md:13` | eligible |
| `Dbg_menu_step_headgear` | `main/game_80063058` | 4 | 720 / 720 | `hard-m7-statefam1.md:16` | excluded: device-bound: constant 2 assignment in hold comparison (docs/hard/hard-m7-statefam1.md:59-62) |
| `Player_post_request` | `main/game_80063BA8` | 5 | 100 / 104 | `hard-m7-mainseventh1.md:19` | excluded: UB: negative subscript before declared object (docs/hard/hard-m7-mainseventh1.md:18-19) |
| `func_80063C30` | `main/game_80063BA8` | 31 | 704 / 704 | `hard-m7-mainseventh1.md:18` | excluded: UB: negative subscript before declared object (docs/hard/hard-m7-mainseventh1.md:18-19) |
| `func_8006430C` | `main/game_80064060` | 120 | 1056 / 1040 | `hard-ptrorder.md:590` | excluded: over 1,000 B |
| `Save_image_seal` | `main/game_80064060` | 19 | 1828 / 1828 | `hard-m7-mainuntried3.md:18` | excluded: over 1,000 B |
| `func_800664BC` | `main/game_80064060` | 24 | 296 / 300 | `hard.md:606` | excluded: recent retry: hard-m7-mainretry1.md:9 |
| `Game_format_play_time` | `main/game_80064060` | 103 | 448 / 452 | `hard-m7-mainleast1.md:15` | excluded: recent retry: hard-m7-mainleast1.md:15 |
| `func_80067B7C` | `main/game_80064060` | 62 | 404 / 404 | `hard-m7-mainbig4.md:21` | eligible |
| `func_80067D10` | `main/game_80064060` | 20 | 264 / 264 | `hard-m7-devsweep2.md:87` | excluded: recent retry: hard-m7-mainleast1.md:12; recorded device: docs/hard/hard-m7-devsweep2.md:87 |
| `func_80067E6C` | `main/game_80064060` | 89 | 388 / 396 | `hard.md:609` | eligible |

## Retry figures

`Island_map_marker_draw` is MATCHING; the other retried bodies remain FUNCTIONAL.
The measured inventory above is the immutable starting snapshot; end figures below are measured separately.

| Function | Start lines | End lines | C / expected B | Retained form / remaining difference |
|---|---:|---:|---:|---|
| `func_800177CC` | 4 | 2 | 24 / 20 | Inclusive do-loop with postincrement in the terminating comparison; extra loop-tail move/branch delay scheduling. Twin form also applied to `func_800177E0`. |
| `func_800177E0` | 4 | 4 | 28 / 24 | Same inclusive do-loop; one instruction smaller, score 300 to 115. Constant setup and loop-tail scheduling remain. |
| `func_800177F8` | 4 | 3 | 40 / 40 | Inclusive early-return scan, end comparison reversed. Constant/load registers and return delay slot remain. |
| `Actor_stage_reset` | 5 | 5 | 528 / 528 | Baseline typed actor retained. Nested controls give the same result; a named controls pointer is 54 lines / 540 B, save pointer scoped into the load branch 104 / 564 B. Prologue actor/mode save order remains. |
| `func_8001E4C4` | 6 | 6 | 140 / 140 | Baseline two-table walk retained. Natural for/while counters tie; indexed tables and postincrement byte loads are worse. Saved-register assignment differs. |
| `func_8003EEC0` | 6 | 6 | 712 / 712 | Baseline retained. Full typed actor is 43 lines / 724 B, typed aim subrecord 63 / 728 B; positive short-circuit test ties. Call delay slot and relocation labels differ. |
| `func_8001782C` | 8 | 7 | 52 / 52 | Reversed end comparison; register allocation remains. Complement spelling gives 7 lines but 44 B / score 625, so not retained. |
| `Map_window_draw` | 10 | 10 | 356 / 360 | Baseline retained. Real typed scratchpad window is 49 / 352 B; initializing pad before GTE call 11 / 356 B. Stack pad store and first bound load timing remain. |
| `func_8002CB18` | 18 | 18 | 196 / 196 | Baseline retained. Typed record cursor gives 41 / 160 B, typed tail 36 / 164 B; unsigned packed loads tie. Independent queue/callback fixture committed first, 2,066,697 checks; angle-shift and store-order mutants killed. |
| `Stage_choice_increment` | 21 | 6 | 132 / 132 | Typed 128-word row and explicit choice increment. Only address-add operand order plus relocation labels differ. Existing fixture passes 98,562 checks. Twin `Stage_choice_set` already uses the row form; its cancelling-index form remains excluded. |
| `func_800267AC` | 22 | 22 | 416 / 416 | Baseline retained. Typed 12-byte records tie; typed scratch vector 34 / 416 B, named model LODs 33 / 420 B, nested depth branches 34 / 408 B. Saved mask/group registers and prologue scheduling differ. Independent GTE/callback fixture committed first; 411,103 checks, both threshold-equality and bitmap-clear mutants killed. |
| `func_8001AA8C` | 25 | 13 | 460 / 460 | Natural separate play calls and priority store before mode. Existing fixture passes 14,155,786 checks. Remaining sound-state base addressing and call scheduling; no early one-use pointer introduced. |
| `func_80058F18` | 25 | 25 | 988 / 996 | Baseline retained. Typed choice record 63 / 920 B, counter-before-choice stores 51 / 944 B, s32 old index 51 / 964 B; nested active condition ties. Narrow old-index shifts, branch-delay stores and held-mask scheduling remain. |
| `func_800137D4` | 28 | 13 | 188 / 188 | Direct 4096-word array tail view; ordering-table address registers and relocations remain. Typed table/index locals tie the original 28 / 184 B. Independent callback/alias fixture committed first; 13,824 checks, wrong-selector and tail-word mutants killed. |
| `func_800176DC` | 28 | 28 | 116 / 88 | Baseline retained. Named 32-byte block with eight load-before-store temporaries ties; aggregate snapshot gives 39 / 168 B. Aggregate assignment is unsuitable for the fixture's partially overlapping copies. Load/store scheduling remains. |
| `func_8002FA38` | 28 | 16 | 440 / 444 | Initialize the entry cursor after class decoding. Separate typed object is 32 / 448 B; typed three-word entry payload 27 / 436 B. Remaining cursor/index register assignment and call-delay scheduling; no parked aliases introduced. |
| `func_80042094` | 29 | 29 | 184 / 192 | Baseline retained. Typed controls view, signed held value and right-first declarations tie. Inline left condition is 32 / 192 B. Target holds the dead held-mask register across calls; no scheduling lifetime extension added. |
| `StgFx_spray` | 29 | 29 | 764 / 764 | Baseline retained. Typed particle view ties; direct odds argument 31 / 764 B, decrementing count 71 / 752 B. Prologue saved-argument order and relocations remain. |
| `func_8004AC8C` | 31 | 31 | 500 / 508 | Baseline retained. Nested z-group condition is 24 / 476 B, reducing line count but enlarging the size gap from 8 to 32 bytes; ternary abs is 55 / 476 B. Compiler folds/merges negative absolute-value branches unlike the target. |
| `Light_fixed_models` | 34 | 34 | 464 / 468 | Baseline retained. Typed eight-byte light rows, four-byte color columns and word-strided item lists tie; zero-based list loop is 36 / 464 B. Matrix stores and loop-register order differ. |
| `func_800598C8` | 35 | 35 | 628 / 636 | Baseline retained. Typed five-byte answer record is 51 / 628 B; local text block and signed old index tie. Text-slot pointer load timing and effect-branch scheduling differ. |
| `func_80015DB4` | 37 | 18 | 308 / 308 | Snapshot the real frame buffer after the final callback and address the ordering-table tail as a 4096-word row. Address-register choices and call scheduling remain. Independent 24-call fixture committed first, 39,168 checks; tail, scratch selector and call-order mutants killed. |
| `func_8001A968` | 38 | 35 | 288 / 292 | Decode voice/count before calculating the tone address; read the real bank halfword field. Loop saved-register assignment remains. Independent callback-mutation fixture committed first, 96,428 checks; voice-limit, tone-stride and bank-reload mutants killed. Typed command alone ties; rotated loop is 45 / 292 B. |
| `func_80012BC4` | 39 | 29 | 192 / 188 | Reload the kernel TCB-base word on each slot, as the asm does. Existing fixture passes 804 checks. Remaining gp/TCB-base register choices and initialization scheduling; a source-table cursor is 40 / 180 B. |
| `func_800414F0` | 39 | 39 | 596 / 604 | Baseline retained. Removing the dead vector, with defined fixed-point arithmetic and high-half field reads, gives 64 / 580 B; typed scratch facing vector 74 / 588 B. Stack layout and bound-comparison registers differ. |
| `Stage_choice_setup` | 43 | 43 | 764 / 764 | Baseline retained. Natural nested answer ranges give 68 / 764 B, negative-first 72 / 764 B, unsigned answer range 64 / 756 B; loading units before tag ties. Answer compare tree and loop registers differ. |
| `func_8002D320` | 44 | 44 | 232 / 228 | Baseline retained. Typed 12-byte delta records with unsigned wrapping sums tie; typed keyframe fields give 46 / 240 B, record-count loop 54 / 208 B. Packed count decoding and loop-register allocation differ. |
| `func_8005AB78` | 46 | 46 | 300 / 304 | Baseline retained. Direct argument fields and margin-before-flag stores tie; if/else state form 51 / 296 B, advancing the parse cursor first 47 / 300 B. Repeated state/cursor loads in the target are folded by the compiler. |
| `func_8002C8CC` | 47 | 47 | 320 / 324 | Baseline retained. Typed queue record is 66 / 268 B, queue plus actor fields 67 / 268 B. Target keeps index and byte offset live across the probe and forms field addresses separately. |
| `func_8005BFC0` | 48 | 48 | 296 / 292 | Baseline retained. Shared seconds and subframe locals tie. Quotient calculation order and register choices differ; each glyph read/store retains its overlap order. |
| `Map_cells_around_point` | 48 | 42 | 488 / 480 | Group the four corner stores naturally by coordinate axis, using paired assignments. Typed grid is 92 / 496 B, unsigned corner fields tie at 48, separate stores 46. Fixture passes 158,503 checks; grid-bound and corner-load scheduling remain. |
| `func_8001DA8C` | 50 | 38 | 584 / 580 | Natural nested mode tests. Loading the flag cursor at use is 39 / 576 B; combining that with the nested tests is 39 / 576 B. Fixture passes 93,636 checks; flag-store and branch-delay scheduling remain. |
| `Island_map_marker_draw` (was `func_80062880`) | 52 | 0 | 352 / 352 | MATCHING: paired x/y corner stores and explicit if/else entry-point clamp. Existing independent fixture passes (11 aggregate checks over all stage bytes, entry edges, packet memory, real AddPrim and flawed-model controls). Named marker and its point table in a separate sym commit. |
| `func_8006227C` | 55 | 53 | 248 / 236 | Advance a natural unsigned position cursor by seven each digit, as the assembly does. Typed 20-byte digit packet ties at 55; typed packet plus cursor ties the retained 53. Fixture passes 57,346 checks; divide/packet scheduling remains. |
| `func_80062118` | 57 | 57 | 340 / 356 | Baseline retained. Typed 20-byte sprite, split nested number calls and separate initial primitive cursor all tie. Call/packet-store scheduling differs. |
| `func_80067B7C` | 62 | 62 | 404 / 404 | Baseline retained. Shared seconds/minutes/hours gives 75 / 400 B; precomputed six digit locals 79 / 400 B. Division and digit-call register allocation remains. |
| `func_8002C794` | 64 | 64 | 304 / 312 | Baseline retained. Typed queue record gives 67 / 256 B; defined unsigned packed shifts keep the same worse figures. Queue pointer load and packed-byte scheduling remains. |
| `func_8005CCF4` | 66 | 66 | 504 / 520 | Baseline retained. Typed eight-byte gauge slot gives 70 / 508 B; removing the duplicate x2 assignment ties. Division and packet-store scheduling remains. |
| `func_8004E490` | 67 | 67 | 704 / 704 | Baseline retained. Typed four-halfword bounds and explicit wrapping interpolation products both tie. Clip-edge register allocation and branch scheduling remain. No fix to propagate to mirrored func_8004E750. |

### Protected farm searches

Each submitted search uses `--where nfs --time 30m --cores 4`, configured compiler flags,
and canonical function declarations appended to compiler input outside the mutated source.
Every imported real callee plus the entry point is protected; function/external type mutation weights are zero.
The unchanged baseline compiles and deliberately incompatible signatures fail with conflicting-type errors.

| Function | Servbot / farm job | Result |
|---|---|---|
| `func_800177CC` | j429 / wo85fypa | Completed 1,800 s, 190,322 iterations, 1,155 errors; best score 5 rejected: assigns `new_var = new_var2` before new_var2 is initialized and tests that indeterminate pointer. |
| `func_800177E0` | j430 / wo8ai6nh | Completed 1,800 s, 185,563 iterations, 1,095 errors; best score 15 rejected: same uninitialized-pointer assignment and parked -1 local. |
| `func_800177F8` | j431 / woeaw7t7 | Score zero after 8,449 iterations / 110 s. Rejected: parks -1 in a local and hoists `new_var2 = &*first` outside the loop, then reads that stale pointer after `first++`; not equivalent C. |
| `Actor_stage_reset` | j434 / wohfosqh | Completed 1,800 s, 113,602 iterations, 13,095 errors; score 10 uses an unnecessary argument-copy local, rejected. j432 failed before submission on the wrapper's missing MASPSX cpp flag; corrected wrapper preserves all configured flags. |
| `func_8001E4C4` | j435 / wohfakk2 | Completed 1,800 s, 142,563 iterations, 2,543 errors; score 20 adds a one-shot do-while around the counter/pointer increments. No natural matched form obtained; baseline retained. |
| `func_8003EEC0` | j436 / wohg6w74 | Completed 1,800 s, 87,616 iterations, 1,544 errors; score 175 rejected: overwrites the live target address with func_80041044's result, then uses it in the distance call. |
| `func_8001782C` | j433 / wogp5h0r | Completed 1,800 s, 152,041 iterations, 1,217 errors; score 55 rejected: replaces a with a & b before the complement, a redundant algebraic scheduling form. |
| `Stage_choice_increment` | j438 / woz3rvga | Completed 1,800 s, 68,537 iterations, 2,244 errors; no output candidate scored better than the protected starting form. Retained natural row form is 6 lines / 132 B. |
| `Island_map_marker_draw` (submitted as `func_80062880`) | j439 / wqwx7dux | Completed 1,800 s, 178,369 iterations, 7,523 errors; best candidate score 20 introduces a one-use char condition before the ternary. Not adopted: the independently found natural if/else clamp already gives a device-free score-zero match. |

No compiler setting, real signature, or excluded function is changed.

## Eligible ranking before retries

| Rank | Function | Lines | C / expected B |
|---:|---|---:|---:|
| 1 | `func_800177CC` | 4 | 28 / 20 |
| 2 | `func_800177E0` | 4 | 32 / 24 |
| 3 | `func_800177F8` | 4 | 40 / 40 |
| 4 | `Actor_stage_reset` | 5 | 528 / 528 |
| 5 | `func_8001E4C4` | 6 | 140 / 140 |
| 6 | `func_8003EEC0` | 6 | 712 / 712 |
| 7 | `func_8001782C` | 8 | 52 / 52 |
| 8 | `Map_window_draw` | 10 | 356 / 360 |
| 9 | `func_8002CB18` | 18 | 196 / 196 |
| 10 | `Stage_choice_increment` | 21 | 132 / 132 |
| 11 | `func_800267AC` | 22 | 416 / 416 |
| 12 | `func_8001AA8C` | 25 | 436 / 460 |
| 13 | `func_80058F18` | 25 | 988 / 996 |
| 14 | `func_800137D4` | 28 | 184 / 188 |
| 15 | `func_800176DC` | 28 | 116 / 88 |
| 16 | `func_8002FA38` | 28 | 448 / 444 |
| 17 | `func_80042094` | 29 | 184 / 192 |
| 18 | `StgFx_spray` | 29 | 764 / 764 |
| 19 | `func_8004AC8C` | 31 | 500 / 508 |
| 20 | `Light_fixed_models` | 34 | 464 / 468 |
| 21 | `func_800598C8` | 35 | 628 / 636 |
| 22 | `func_80015DB4` | 37 | 312 / 308 |
| 23 | `func_8001A968` | 38 | 288 / 292 |
| 24 | `func_80012BC4` | 39 | 180 / 188 |
| 25 | `func_800414F0` | 39 | 596 / 604 |
| 26 | `Stage_choice_setup` | 43 | 764 / 764 |
| 27 | `func_8002D320` | 44 | 232 / 228 |
| 28 | `func_8005AB78` | 46 | 300 / 304 |
| 29 | `func_8002C8CC` | 47 | 320 / 324 |
| 30 | `Map_cells_around_point` | 48 | 488 / 480 |
| 31 | `func_8005BFC0` | 48 | 296 / 292 |
| 32 | `func_8001DA8C` | 50 | 584 / 580 |
| 33 | `Island_map_marker_draw` | 52 | 352 / 352 |
| 34 | `func_8006227C` | 55 | 248 / 236 |
| 35 | `func_80062118` | 57 | 340 / 356 |
| 36 | `func_80067B7C` | 62 | 404 / 404 |
| 37 | `func_8002C794` | 64 | 304 / 312 |
| 38 | `func_8005CCF4` | 66 | 504 / 520 |
| 39 | `func_8004E490` | 67 | 704 / 704 |
| 40 | `func_80030D30` | 68 | 412 / 440 |
| 41 | `func_80027678` | 70 | 476 / 500 |
| 42 | `func_800441CC` | 70 | 560 / 592 |
| 43 | `func_800394AC` | 71 | 316 / 316 |
| 44 | `Light_stage_models` | 71 | 536 / 524 |
| 45 | `func_8004E750` | 71 | 704 / 704 |
| 46 | `Moji_cmd_B8_answer_list_build` | 74 | 928 / 928 |
| 47 | `func_80027D94` | 75 | 472 / 484 |
| 48 | `func_8004ECD0` | 77 | 704 / 704 |
| 49 | `func_8005BCE4` | 77 | 576 / 556 |
| 50 | `func_8003A264` | 78 | 332 / 336 |
| 51 | `func_80027BE0` | 80 | 408 / 436 |
| 52 | `func_8004920C` | 84 | 596 / 572 |
| 53 | `func_80048EA4` | 87 | 940 / 872 |
| 54 | `func_80039630` | 89 | 440 / 440 |
| 55 | `func_80067E6C` | 89 | 388 / 396 |
| 56 | `func_800501E8` | 92 | 532 / 536 |
| 57 | `func_8001B89C` | 93 | 676 / 688 |
| 58 | `func_80061C50` | 96 | 412 / 444 |
| 59 | `func_8004EF90` | 97 | 412 / 448 |
| 60 | `func_8004AF28` | 99 | 720 / 696 |
| 61 | `func_80061E0C` | 99 | 596 / 540 |
| 62 | `func_80024BAC` | 101 | 32 / 416 |
| 63 | `func_80061A2C` | 111 | 528 / 548 |
| 64 | `func_80049470` | 116 | 780 / 764 |
| 65 | `func_80027F78` | 118 | 864 / 932 |
| 66 | `func_8004FF14` | 120 | 768 / 724 |
| 67 | `func_8002D9A0` | 125 | 824 / 740 |
| 68 | `func_80040818` | 125 | 760 / 724 |
| 69 | `Effect_draw_radial_lines` | 128 | 860 / 928 |
| 70 | `func_8004EA10` | 134 | 660 / 704 |
| 71 | `func_8003A918` | 136 | 724 / 780 |
| 72 | `func_8003606C` | 138 | 212 / 552 |
| 73 | `func_80037FB4` | 147 | 876 / 880 |
| 74 | `func_800238B4` | 149 | 872 / 852 |
| 75 | `func_8004F150` | 152 | 736 / 764 |
| 76 | `func_8002E7A8` | 161 | 412 / 680 |
| 77 | `func_80051BE4` | 162 | 700 / 804 |
| 78 | `func_80047354` | 204 | 668 / 848 |
| 79 | `func_800272D0` | 212 | 952 / 936 |
| 80 | `func_8002E3D0` | 214 | 980 / 984 |
| 81 | `func_8002AEE4` | 251 | 600 / 996 |

## Not reached after the bounded retry pass

The device-bound launch-pitch function is excluded; the remaining eligible functions below need the next closest-first round. These are individually measured starting figures, not estimates.

| Next | Function | Lines off | C / expected B |
|---:|---|---:|---:|
| 1 | `func_80027678` | 70 | 476 / 500 |
| 2 | `func_800441CC` | 70 | 560 / 592 |
| 3 | `func_800394AC` | 71 | 316 / 316 |
| 4 | `Light_stage_models` | 71 | 536 / 524 |
| 5 | `func_8004E750` | 71 | 704 / 704 |
| 6 | `Moji_cmd_B8_answer_list_build` | 74 | 928 / 928 |
| 7 | `func_80027D94` | 75 | 472 / 484 |
| 8 | `func_8004ECD0` | 77 | 704 / 704 |
| 9 | `func_8005BCE4` | 77 | 576 / 556 |
| 10 | `func_8003A264` | 78 | 332 / 336 |
| 11 | `func_80027BE0` | 80 | 408 / 436 |
| 12 | `func_8004920C` | 84 | 596 / 572 |
| 13 | `func_80048EA4` | 87 | 940 / 872 |
| 14 | `func_80039630` | 89 | 440 / 440 |
| 15 | `func_80067E6C` | 89 | 388 / 396 |
| 16 | `func_800501E8` | 92 | 532 / 536 |
| 17 | `func_8001B89C` | 93 | 676 / 688 |
| 18 | `func_80061C50` | 96 | 412 / 444 |
| 19 | `func_8004EF90` | 97 | 412 / 448 |
| 20 | `func_8004AF28` | 99 | 720 / 696 |
| 21 | `func_80061E0C` | 99 | 596 / 540 |
| 22 | `func_80024BAC` | 101 | 32 / 416 |
| 23 | `func_80061A2C` | 111 | 528 / 548 |
| 24 | `func_80049470` | 116 | 780 / 764 |
| 25 | `func_80027F78` | 118 | 864 / 932 |
| 26 | `func_8004FF14` | 120 | 768 / 724 |
| 27 | `func_8002D9A0` | 125 | 824 / 740 |
| 28 | `func_80040818` | 125 | 760 / 724 |
| 29 | `Effect_draw_radial_lines` | 128 | 860 / 928 |
| 30 | `func_8004EA10` | 134 | 660 / 704 |
| 31 | `func_8003A918` | 136 | 724 / 780 |
| 32 | `func_8003606C` | 138 | 212 / 552 |
| 33 | `func_80037FB4` | 147 | 876 / 880 |
| 34 | `func_800238B4` | 149 | 872 / 852 |
| 35 | `func_8004F150` | 152 | 736 / 764 |
| 36 | `func_8002E7A8` | 161 | 412 / 680 |
| 37 | `func_80051BE4` | 162 | 700 / 804 |
| 38 | `func_80047354` | 204 | 668 / 848 |
| 39 | `func_800272D0` | 212 | 952 / 936 |
| 40 | `func_8002E3D0` | 214 | 980 / 984 |
| 41 | `func_8002AEE4` | 251 | 600 / 996 |

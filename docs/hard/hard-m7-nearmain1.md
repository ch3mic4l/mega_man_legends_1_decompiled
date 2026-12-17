# m7-nearmain1 r1 main retry measurements

Base `70ddaca262e95c52e876ed80eb4a58eeef22072d`. Figures are linked differing lines / diff.py score / built:target bytes. The guarded comparison enables all FUNCTIONAL bodies in the unit. The isolated comparison enables only the named function and keeps the same compiler settings and expected ELF. The isolated baseline on each ruled row records the existing body's distance.

## func_8003EEC0

The isolated baseline differs at the `func_8003F224` call. The target loads 2 into a1 in the preceding branch delay slot and moves the actor pointer into a0 in the call delay slot. The existing C puts the constant in the call delay slot. The guarded unit also shifts offsets for calls within the unit. The tested forms retain the target and flag short circuit and use the a1 mode argument when the call is reached. The two farm seeds used a result guard with F1 and a mode derived from the tested mask. The initial mode/status declarations after statements failed under C89; moving the declarations to the start of the body gave the rows below.

| Form | Linked result |
| --- | --- |
| `baseline` | 6 / 225 / 712:712 |
| `gatedmode` | 8 / 240 / 712:712 |
| `guard-f1` | 25 / 720 / 716:712 |
| `sharedmode` | 6 / 225 / 712:712 |
| `status-f1` | 6 / 225 / 712:712 |
| `status` | 28 / 445 / 720:712 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p94qle46` | `status-f1` | not run: farm queue, cancelled after 2706 s |
| `p98bgtqk` | `gatedmode` | not run: farm queue, cancelled after 2705 s |

## func_800414F0

The guarded baseline can left-shift negative coordinate values and passes a three-halfword angle array as an SVECTOR. The scratch forms use unsigned fixed-point addition with sign-extended halfword products. The typed forms give the caller's pool member and zero-angle local real SVECTOR types, pass an actual s16 array to the horizontal-distance callee, and use the saved probe fields in subsequent tests. The native RotMatrixYXZ reads vx, vy and vz. An in-function rotation copy was farther away. The earlier six-line, 604/604 B result in .team/m7-mainfresh2-r1-report.md:32 remained at score 30 after its short farm run p6maydck. Collection this time found its run folder gone. The winning form initializes loop count, margin, and probe distance in that order, then increments the margin and distance in the body. The isolated and normal linked match both cover 604 bytes. The normal build still links the guarded caller from its original assembly. Enabling the caller alone leaves the same 14 lines, score 70, and 788/788 bytes before and after the typed calls. The distance helpers receive actual three-halfword position arrays. RotMatrixYXZ reads offsets 0, 2, and 4 in both the PS1 implementation and PC port. The rename comparison uses the same link at the name Actor_probe_reach_box. In the trial labels lowercase xyz gives the order of the probe assignments, uppercase XYZ the order of transformed-coordinate loads, and digits the position-array store order. Loop labels use t for count, w for margin, and z for probe distance. The first group gives initialization order. The body and for groups give where their listed increments run.

| Form | Linked result |
| --- | --- |
| `after-rename-loop-wtz-body-w-isolated` | 2 / 60 / 604:604 |
| `after-rename-loop-wtz-body-z-isolated` | 5 / 105 / 604:604 |
| `after-rename-loop-wtz-for-wz-isolated` | 5 / 105 / 604:604 |
| `after-rename-loop-wtz-for-zw-isolated` | 6 / 120 / 604:604 |
| `after-rename-loop-wzt-body-w-isolated` | 3 / 270 / 604:604 |
| `after-rename-loop-wzt-body-wz-isolated` | 3 / 270 / 604:604 |
| `after-rename-loop-wzt-body-z-isolated` | 6 / 315 / 604:604 |
| `after-rename-loop-wzt-body-zw-isolated` | 6 / 315 / 604:604 |
| `after-rename-loop-wzt-for-wz-isolated` | 6 / 315 / 604:604 |
| `after-rename-loop-wzt-for-zw-isolated` | 7 / 330 / 604:604 |
| `after-rename-loop-ztw-body-wz-isolated` | 3 / 210 / 604:604 |
| `after-rename-loop-ztw-body-zw-isolated` | 6 / 255 / 604:604 |
| `baseline-isolated` | 39 / 1742 / 596:604 |
| `baseline` | 39 / 1742 / 596:604 |
| `cast` | 42 / 2342 / 596:604 |
| `loop-bound-XZ-isolated` | 5 / 65 / 604:604 |
| `loop-bound-Xv-isolated` | 16 / 320 / 604:604 |
| `loop-bound-vZ-isolated` | 31 / 840 / 600:604 |
| `loop-bound-vv-isolated` | 31 / 1015 / 600:604 |
| `loop-twz-body-w-isolated` | 0 / 0 / 604:604 (MATCH) |
| `loop-twz-body-wz-isolated` | 0 / 0 / 604:604 (MATCH) |
| `loop-twz-body-wz-three-isolated` | 0 / 0 / 604:604 (MATCH) |
| `loop-twz-body-z-isolated` | 3 / 45 / 604:604 |
| `loop-twz-body-zw-isolated` | 3 / 45 / 604:604 |
| `loop-twz-for-wz-isolated` | 3 / 45 / 604:604 |
| `loop-twz-for-zw-isolated` | 4 / 60 / 604:604 |
| `loop-tzw-body-w-isolated` | 2 / 20 / 604:604 |
| `loop-tzw-body-wz-isolated` | 2 / 20 / 604:604 |
| `loop-tzw-body-z-isolated` | 5 / 65 / 604:604 |
| `loop-tzw-body-zw-isolated` | 5 / 65 / 604:604 |
| `loop-tzw-for-wz-isolated` | 5 / 65 / 604:604 |
| `loop-tzw-for-zw-isolated` | 6 / 80 / 604:604 |
| `loop-wtz-body-w-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wtz-body-wz-isolated` | 2 / 60 / 604:604 |
| `loop-wtz-body-z-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wtz-body-zw-isolated` | 5 / 105 / 604:604 |
| `loop-wtz-for-wz-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wtz-for-zw-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-body-w-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-body-wz-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-body-z-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-body-zw-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-for-wz-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-wzt-for-zw-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-ztw-body-w-isolated` | 3 / 210 / 604:604 |
| `loop-ztw-body-wz-isolated` | Comparison interrupted: `ninja -n expected/us/main/src/main/game_8003BE40.c.o` failed: ninja: error: unknown target 'expected/us/main/src/main/game_8003BE40.c.o' |
| `loop-ztw-body-z-isolated` | 6 / 255 / 604:604 |
| `loop-ztw-body-zw-isolated` | Comparison interrupted: build/us/main.elf is out of date (ninja has work to do for it), so its addresses are not this tree's: run `nice ninja -j16 build/us/main.elf` or `make` first, or pass --by-name to compare the symbols by name (no build is touched here) |
| `loop-ztw-for-wz-isolated` | 6 / 255 / 604:604 |
| `loop-ztw-for-zw-isolated` | 7 / 270 / 604:604 |
| `loop-zwt-body-w-isolated` | 2 / 120 / 604:604 |
| `loop-zwt-body-wz-isolated` | 2 / 120 / 604:604 |
| `loop-zwt-body-z-isolated` | 5 / 165 / 604:604 |
| `loop-zwt-body-zw-isolated` | 5 / 165 / 604:604 |
| `loop-zwt-for-wz-isolated` | 5 / 165 / 604:604 |
| `loop-zwt-for-zw-isolated` | 6 / 180 / 604:604 |
| `promotion-linked` | 0 / 0 / 604:604 (MATCH) |
| `shift-mult` | 39 / 1742 / 596:604 |
| `shift-order-xazy-fields-reuse-array-mult` | 54 / 2180 / 592:604 |
| `shift-order-xazy-fields-reuse-mult` | 54 / 2180 / 592:604 |
| `shift-order-xazy-mult` | 54 / 2180 / 592:604 |
| `shift-order-xazy-reuse-mult` | 54 / 2180 / 592:604 |
| `shift-order-xyza-mult` | 45 / 1563 / 592:604 |
| `shift-order-xzay-fields-reuse-array-mult` | 37 / 1438 / 592:604 |
| `shift-order-xzay-fields-reuse-mult` | 37 / 1438 / 592:604 |
| `shift-order-xzay-mult` | 37 / 1438 / 592:604 |
| `shift-order-xzay-reuse-mult` | 37 / 1438 / 592:604 |
| `shift-order-xzya-fields-reuse-array-mult` | 32 / 1574 / 592:604 |
| `shift-order-xzya-fields-reuse-array-rot-mult` | 80 / 3304 / 624:604 |
| `shift-order-xzya-fields-reuse-mult` | 32 / 1574 / 592:604 |
| `shift-order-xzya-mult` | 32 / 1574 / 592:604 |
| `shift-order-xzya-reuse-mult` | 32 / 1574 / 592:604 |
| `shift-xzy` | 65 / 3362 / 592:604 |
| `shift` | 42 / 2342 / 596:604 |
| `trial-assign-xYZXz12y0-arr-typed` | 50 / 2033 / 616:604 |
| `trial-assign-xYZXz12y0-short-typed` | 50 / 2033 / 616:604 |
| `trial-assign-xYZXz1y20-arr-typed` | 52 / 2255 / 612:604 |
| `trial-assign-xYZXz1y20-short-typed` | 52 / 2255 / 612:604 |
| `trial-assign-xYZXzy120-arr-typed` | 51 / 2055 / 612:604 |
| `trial-assign-xYZXzy120-short-typed` | 51 / 2055 / 612:604 |
| `trial-assign-xzXYZy012-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzXYZy021-short-typed` | 17 / 99 / 604:604 |
| `trial-assign-xzXYZy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzXYZy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzXYZy201-short-typed-isolated` | 12 / 82 / 604:604 |
| `trial-assign-xzXYZy201-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzXYZy210-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzXZYy012-short-typed` | 12 / 78 / 604:604 |
| `trial-assign-xzXZYy021-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzXZYy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzXZYy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzXZYy201-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzXZYy210-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzY1Z2X0y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-assign-xzY1Z2X0y-short-typed` | 41 / 1558 / 600:604 |
| `trial-assign-xzYXZy012-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYXZy021-short-typed` | 17 / 99 / 604:604 |
| `trial-assign-xzYXZy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYXZy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYXZy201-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzYXZy210-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzYZX120y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-assign-xzYZX120y-short-typed` | 41 / 1558 / 600:604 |
| `trial-assign-xzYZX12y0-arr-typed` | 26 / 547 / 604:604 |
| `trial-assign-xzYZX12y0-short-typed` | 26 / 547 / 604:604 |
| `trial-assign-xzYZXy012-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYZXy021-short-typed` | 17 / 99 / 604:604 |
| `trial-assign-xzYZXy102-arr-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYZXy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYZXy120-arr-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzYZXy201-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzYZXy210-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzZXYy012-short-typed` | 12 / 78 / 604:604 |
| `trial-assign-xzZXYy021-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzZXYy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzZXYy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzZXYy201-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzZXYy210-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzZYXy012-short-typed` | 12 / 78 / 604:604 |
| `trial-assign-xzZYXy021-short-typed` | 13 / 87 / 604:604 |
| `trial-assign-xzZYXy102-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzZYXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign-xzZYXy201-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzZYXy210-short-typed` | 17 / 107 / 604:604 |
| `trial-assign-xzyXYZ012-short-typed-isolated` | 10 / 60 / 604:604 |
| `trial-assign-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign-xzyXYZ021-short-typed` | 12 / 74 / 604:604 |
| `trial-assign-xzyXYZ102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyXYZ120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyXYZ201-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyXYZ210-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyXZY012-short-typed` | 18 / 113 / 604:604 |
| `trial-assign-xzyXZY021-short-typed` | 18 / 117 / 604:604 |
| `trial-assign-xzyXZY102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyXZY120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyXZY201-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyXZY210-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyYXZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign-xzyYXZ021-short-typed` | 12 / 74 / 604:604 |
| `trial-assign-xzyYXZ102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyYXZ120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyYXZ201-short-typed` | 15 / 147 / 604:604 |
| `trial-assign-xzyYXZ210-short-typed` | 15 / 147 / 604:604 |
| `trial-assign-xzyYZX012-short-typed-isolated` | 10 / 60 / 604:604 |
| `trial-assign-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign-xzyYZX021-short-typed` | 12 / 74 / 604:604 |
| `trial-assign-xzyYZX102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyYZX120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyYZX201-short-typed` | 15 / 147 / 604:604 |
| `trial-assign-xzyYZX210-short-typed` | 15 / 147 / 604:604 |
| `trial-assign-xzyZXY012-short-typed` | 18 / 113 / 604:604 |
| `trial-assign-xzyZXY021-short-typed` | 18 / 117 / 604:604 |
| `trial-assign-xzyZXY102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyZXY120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyZXY201-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyZXY210-short-typed` | 20 / 177 / 604:604 |
| `trial-assign-xzyZYX012-short-typed` | 18 / 113 / 604:604 |
| `trial-assign-xzyZYX021-short-typed` | 18 / 117 / 604:604 |
| `trial-assign-xzyZYX102-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyZYX120-short-typed` | 19 / 155 / 604:604 |
| `trial-assign-xzyZYX201-short-typed` | 15 / 147 / 604:604 |
| `trial-assign-xzyZYX210-short-typed` | 15 / 147 / 604:604 |
| `trial-assign_aliasarr-xzXYZy201-short-typed` | 13 / 87 / 604:604 |
| `trial-assign_aliasarr-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign_aliasarr-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign_combined-xzXYZy201-short-typed` | 15 / 127 / 604:604 |
| `trial-assign_combined-xzyXYZ012-short-typed-isolated` | 5 / 65 / 604:604 |
| `trial-assign_combined-xzyXYZ012-short-typed` | 6 / 70 / 604:604 |
| `trial-assign_combined-xzyYZX012-short-typed` | 6 / 70 / 604:604 |
| `trial-assign_counter-xzYZXy120-short-typed` | 22 / 420 / 600:604 |
| `trial-assign_decl-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign_div-xzYZXy120-short-typed` | 25 / 1585 / 616:604 |
| `trial-assign_do-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign_early-xzYZXy120-short-typed` | 35 / 830 / 600:604 |
| `trial-assign_for-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign_linearw-xzXYZy201-short-typed` | 15 / 127 / 604:604 |
| `trial-assign_linearw-xzYZXy120-short-typed` | 12 / 100 / 604:604 |
| `trial-assign_linearw-xzyXYZ012-short-typed` | 6 / 70 / 604:604 |
| `trial-assign_linearw-xzyYZX012-short-typed` | 6 / 70 / 604:604 |
| `trial-assign_loadu-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-assign_moveuse-xzXYZy201-short-typed` | 21 / 412 / 608:604 |
| `trial-assign_moveuse-xzyXYZ012-short-typed` | 16 / 387 / 608:604 |
| `trial-assign_moveuse-xzyYZX012-short-typed` | 16 / 387 / 608:604 |
| `trial-assign_narrowk-xzYZXy120-short-typed` | 22 / 425 / 608:604 |
| `trial-assign_narroww-xzYZXy120-short-typed` | 28 / 355 / 612:604 |
| `trial-assign_precalc-xzXYZy201-short-typed` | 41 / 1940 / 600:604 |
| `trial-assign_precalc-xzyXYZ012-short-typed` | 41 / 1945 / 600:604 |
| `trial-assign_precalc-xzyYZX012-short-typed` | 41 / 1945 / 600:604 |
| `trial-assign_ptest-xzXYZy201-short-typed` | 14 / 102 / 604:604 |
| `trial-assign_ptest-xzyXYZ012-short-typed` | 12 / 80 / 604:604 |
| `trial-assign_ptest-xzyYZX012-short-typed` | 12 / 80 / 604:604 |
| `trial-assign_reusecx-xzXYZy201-short-typed` | 20 / 127 / 604:604 |
| `trial-assign_reusecx-xzyXYZ012-short-typed` | 18 / 105 / 604:604 |
| `trial-assign_reusecx-xzyYZX012-short-typed` | 18 / 105 / 604:604 |
| `trial-assign_reusecz-xzXYZy201-short-typed` | 33 / 652 / 604:604 |
| `trial-assign_reusecz-xzyXYZ012-short-typed` | 31 / 630 / 604:604 |
| `trial-assign_reusecz-xzyYZX012-short-typed` | 31 / 630 / 604:604 |
| `trial-assign_reusestart-xzXYZy201-short-typed` | 29 / 372 / 600:604 |
| `trial-assign_reusestart-xzyXYZ012-short-typed` | 25 / 340 / 600:604 |
| `trial-assign_reusestart-xzyYZX012-short-typed` | 25 / 340 / 600:604 |
| `trial-assign_startfor-xzXYZy201-short-typed` | 13 / 87 / 604:604 |
| `trial-assign_startfor-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign_startfor-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-assign_strict-xzXYZy201-short-typed` | 19 / 707 / 612:604 |
| `trial-assign_strict-xzyXYZ012-short-typed` | 17 / 685 / 612:604 |
| `trial-assign_strict-xzyYZX012-short-typed` | 17 / 685 / 612:604 |
| `trial-assign_swap-xzYZXy120-short-typed` | 19 / 360 / 604:604 |
| `trial-assign_widey-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-conj-xYZXz12y0-arr-typed` | 50 / 2033 / 616:604 |
| `trial-conj-xYZXz12y0-short-typed` | 50 / 2033 / 616:604 |
| `trial-conj-xYZXz1y20-arr-typed` | 52 / 2255 / 612:604 |
| `trial-conj-xYZXz1y20-short-typed` | 52 / 2255 / 612:604 |
| `trial-conj-xYZXzy120-arr-typed` | 51 / 2055 / 612:604 |
| `trial-conj-xYZXzy120-short-typed` | 51 / 2055 / 612:604 |
| `trial-conj-xzY1Z2X0y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-conj-xzY1Z2X0y-short-typed` | 41 / 1558 / 600:604 |
| `trial-conj-xzYZX120y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-conj-xzYZX120y-short-typed` | 41 / 1558 / 600:604 |
| `trial-conj-xzYZX12y0-arr-typed` | 26 / 547 / 604:604 |
| `trial-conj-xzYZX12y0-short-typed` | 26 / 547 / 604:604 |
| `trial-conj-xzYZXy102-arr-typed` | 17 / 95 / 604:604 |
| `trial-conj-xzYZXy102-short-typed` | 17 / 95 / 604:604 |
| `trial-conj-xzYZXy120-arr-typed` | 17 / 95 / 604:604 |
| `trial-conj-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-conj-xzyXYZ012-arr-typed` | 11 / 65 / 604:604 |
| `trial-conj-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-conj-xzyXYZ012-swap-typed` | 18 / 290 / 604:604 |
| `trial-conj-xzyXYZ012-wide-typed` | 11 / 65 / 604:604 |
| `trial-conj-xzyYZX012-arr-typed` | 11 / 65 / 604:604 |
| `trial-conj-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-conj-xzyYZX012-swap-typed` | 18 / 290 / 604:604 |
| `trial-conj-xzyYZX012-wide-typed` | 11 / 65 / 604:604 |
| `trial-goto-xYZXz12y0-arr-typed` | 50 / 2033 / 616:604 |
| `trial-goto-xYZXz12y0-short-typed` | 50 / 2033 / 616:604 |
| `trial-goto-xYZXz1y20-arr-typed` | 52 / 2255 / 612:604 |
| `trial-goto-xYZXz1y20-short-typed` | 52 / 2255 / 612:604 |
| `trial-goto-xYZXzy120-arr-typed` | 51 / 2055 / 612:604 |
| `trial-goto-xYZXzy120-short-typed` | 51 / 2055 / 612:604 |
| `trial-goto-xzY1Z2X0y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-goto-xzY1Z2X0y-short-typed` | 41 / 1558 / 600:604 |
| `trial-goto-xzYZX120y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-goto-xzYZX120y-short-typed` | 41 / 1558 / 600:604 |
| `trial-goto-xzYZX12y0-arr-typed` | 26 / 547 / 604:604 |
| `trial-goto-xzYZX12y0-short-typed` | 26 / 547 / 604:604 |
| `trial-goto-xzYZXy102-arr-typed` | 17 / 95 / 604:604 |
| `trial-goto-xzYZXy102-short-typed` | 17 / 95 / 604:604 |
| `trial-goto-xzYZXy120-arr-typed` | 17 / 95 / 604:604 |
| `trial-goto-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto-xzyXYZ012-arr-typed` | 11 / 65 / 604:604 |
| `trial-goto-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-goto-xzyXYZ012-swap-typed` | 18 / 290 / 604:604 |
| `trial-goto-xzyXYZ012-wide-typed` | 38 / 475 / 604:604 |
| `trial-goto-xzyYZX012-arr-typed` | 11 / 65 / 604:604 |
| `trial-goto-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-goto-xzyYZX012-swap-typed` | 18 / 290 / 604:604 |
| `trial-goto-xzyYZX012-wide-typed` | 38 / 475 / 604:604 |
| `trial-goto_counter-xzYZXy120-short-typed` | 22 / 420 / 600:604 |
| `trial-goto_decl-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto_div-xzYZXy120-short-typed` | 25 / 1585 / 616:604 |
| `trial-goto_do-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto_early-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto_for-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto_linearw-xzYZXy120-short-typed` | 12 / 100 / 604:604 |
| `trial-goto_loadu-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-goto_narrowk-xzYZXy120-short-typed` | 22 / 425 / 608:604 |
| `trial-goto_narroww-xzYZXy120-short-typed` | 28 / 355 / 612:604 |
| `trial-goto_swap-xzYZXy120-short-typed` | 19 / 360 / 604:604 |
| `trial-goto_widey-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-nest-xYZXz12y0-arr-typed` | 50 / 2033 / 616:604 |
| `trial-nest-xYZXz12y0-short-typed` | 50 / 2033 / 616:604 |
| `trial-nest-xYZXz1y20-arr-typed` | 52 / 2255 / 612:604 |
| `trial-nest-xYZXz1y20-short-typed` | 52 / 2255 / 612:604 |
| `trial-nest-xYZXzy120-arr-typed` | 51 / 2055 / 612:604 |
| `trial-nest-xYZXzy120-short-typed` | 51 / 2055 / 612:604 |
| `trial-nest-xzY1Z2X0y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-nest-xzY1Z2X0y-short-typed` | 41 / 1558 / 600:604 |
| `trial-nest-xzYZX120y-arr-typed` | 41 / 1558 / 600:604 |
| `trial-nest-xzYZX120y-short-typed` | 41 / 1558 / 600:604 |
| `trial-nest-xzYZX12y0-arr-typed` | 26 / 547 / 604:604 |
| `trial-nest-xzYZX12y0-short-typed` | 26 / 547 / 604:604 |
| `trial-nest-xzYZXy102-arr-typed` | 17 / 95 / 604:604 |
| `trial-nest-xzYZXy102-short-typed` | 17 / 95 / 604:604 |
| `trial-nest-xzYZXy120-arr-typed` | 17 / 95 / 604:604 |
| `trial-nest-xzYZXy120-short-typed` | 17 / 95 / 604:604 |
| `trial-nest-xzyXYZ012-arr-typed` | 11 / 65 / 604:604 |
| `trial-nest-xzyXYZ012-short-typed` | 11 / 65 / 604:604 |
| `trial-nest-xzyXYZ012-swap-typed` | 18 / 290 / 604:604 |
| `trial-nest-xzyXYZ012-wide-typed` | 38 / 475 / 604:604 |
| `trial-nest-xzyYZX012-arr-typed` | 11 / 65 / 604:604 |
| `trial-nest-xzyYZX012-short-typed` | 11 / 65 / 604:604 |
| `trial-nest-xzyYZX012-swap-typed` | 18 / 290 / 604:604 |
| `trial-nest-xzyYZX012-wide-typed` | 38 / 475 / 604:604 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p9jywxvw` | `trial-assign-xzyXYZ012-short-typed` | not run: farm queue, cancelled after 2705 s |
| `p9nzfdis` | `trial-assign_combined-xzyXYZ012-short-typed` | not run: farm queue, cancelled after 2704 s |

## Bearing_step_toward_angle

The guarded baseline has potentially overflowing signed subtraction, addition and negation on the s32 parameters. The unsigned wrapping trials retain the MIPS low bits and final sign extension. Narrow variants recompute only the halfword values the function observes. The five-line F1 form puts the result in a3 or a2 instead of v1 while preserving the 112 B extent.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 8 / 105 / 112:112 |
| `baseline` | 8 / 105 / 112:112 |
| `f1-lim` | 18 / 885 / 120:112 |
| `f1-negative` | 16 / 765 / 108:112 |
| `f1` | 5 / 30 / 112:112 |
| `trial-short-return` | 23 / 880 / 120:112 |
| `trial-short-unsigned` | 23 / 620 / 108:112 |
| `trial-short` | 17 / 735 / 112:112 |
| `trial-wrap-block-fromr` | 5 / 30 / 112:112 |
| `trial-wrap-block-limtwo` | 15 / 190 / 108:112 |
| `trial-wrap-block-return` | 9 / 450 / 116:112 |
| `trial-wrap-block-ternary-fromr-userminus` | 16 / 765 / 108:112 |
| `trial-wrap-block-ternary` | 16 / 765 / 108:112 |
| `trial-wrap-fromr` | 8 / 105 / 112:112 |
| `trial-wrap-limtwo` | 14 / 230 / 108:112 |
| `trial-wrap-return` | 12 / 525 / 116:112 |
| `trial-wrap-ternary-fromr-userminus` | 16 / 765 / 108:112 |
| `trial-wrap-ternary` | 16 / 765 / 108:112 |
| `wrap` | 8 / 105 / 112:112 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p94q74lb` | `f1` | not run: farm queue, cancelled after 2705 s |
| `p9jyo1g0` | `trial-wrap-block-return` | not run: farm queue, cancelled after 2705 s |

## func_80057A24

Triage only. Kept the shared void func_8001DA8C declaration. Its v0 residue is not a return value and none of its 591 direct callers reads one. The earlier defined early-selector form had 4 differing lines at 116/112 B. The matching declaration was incompatible (R3). See docs/hard/hard-m7-calleetype1.md:7 and docs/hard/hard-m7-mainfresh1.md:18.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 11 / 520 / 120:112 |
| `baseline` | 10 / 515 / 120:112 |

## func_800133D8

Triage only. The historical match needs a raw word store over the TaskRec header and a per-symbol absolute_externs change. R3/D14 require a covered field operation and there is no approval for this D1 compiler change. The split byte stores leave 8 differing lines at 52/64 B in the isolated link. See docs/hard/hard-m7-union1.md:131 and docs/hard/hard-m7-retry25c.md:10.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 8 / 340 / 52:64 |
| `baseline` | 9 / 345 / 52:64 |

## func_800177CC

The word fill includes last and invokes PC_HOOK(cpu_clear_word) after each write. The target branches with the same pointer it stores through, incrementing in the delay slot. The guarded pointer postincrement saves a copy to compare. The alternatives change the loop test or the cursor representation over the same inclusive range.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 2 / 105 / 24:20 |
| `baseline` | 2 / 105 / 24:20 |
| `break` | 4 / 265 / 28:20 |
| `compare-first` | 2 / 300 / 24:20 |
| `condition` | 2 / 110 / 24:20 |
| `edge-inclusive-conditional-advance-isolated` | 6 / 605 / 36:20 |
| `edge-inclusive-from-first-isolated` | 4 / 275 / 28:20 |
| `edge-inclusive-pointer-end-isolated` | 5 / 560 / 32:20 |
| `edge-inclusive-prefix-test-isolated` | 4 / 275 / 28:20 |
| `jump` | 2 / 300 / 24:20 |
| `postfill` | 4 / 270 / 28:20 |
| `single` | 6 / 430 / 32:20 |
| `trial-comma-condition` | 2 / 300 / 24:20 |
| `trial-increment-first` | 3 / 260 / 28:20 |
| `trial-post-on-branch` | 2 / 300 / 24:20 |
| `trial-remaining` | 6 / 615 / 36:20 |
| `trial-signed-index` | 11 / 1115 / 56:20 |
| `trial-step-conditional` | 2 / 300 / 24:20 |
| `trial-while-update` | 2 / 300 / 24:20 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p94qh6vp` | `condition` | not run: farm queue, cancelled after 2705 s |
| `p9etlbt0` | `trial-increment-first` | not run: farm queue, cancelled after 2706 s |

## func_800177E0

The inclusive all-ones fill has the same cursor issue as func_800177CC. Its target also keeps the -1 fill value live before the loop. The loop trials retain one store per word through last.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 4 / 115 / 28:24 |
| `baseline` | 4 / 115 / 28:24 |
| `break` | 4 / 265 / 32:24 |
| `compare-first` | 4 / 310 / 28:24 |
| `condition` | 4 / 120 / 28:24 |
| `edge-inclusive-conditional-advance-isolated` | 8 / 615 / 40:24 |
| `edge-inclusive-from-first-isolated` | 4 / 275 / 32:24 |
| `edge-inclusive-pointer-end-isolated` | 7 / 800 / 48:24 |
| `edge-inclusive-prefix-test-isolated` | 4 / 275 / 32:24 |
| `jump` | 2 / 300 / 28:24 |
| `postfill` | 4 / 270 / 32:24 |
| `single` | 6 / 430 / 36:24 |
| `trial-comma-condition` | 2 / 300 / 28:24 |
| `trial-increment-first` | 3 / 260 / 32:24 |
| `trial-post-on-branch` | 2 / 300 / 28:24 |
| `trial-remaining` | 8 / 625 / 40:24 |
| `trial-signed-index` | 13 / 1125 / 60:24 |
| `trial-step-conditional` | 2 / 300 / 28:24 |
| `trial-while-update` | 2 / 300 / 28:24 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p95difx5` | `condition` | not run: farm queue, cancelled after 2704 s |
| `p9eteapr` | `trial-increment-first` | not run: farm queue, cancelled after 2705 s |

## func_800177F8

The target keeps -1 live before the loop for both the comparison and the failure return. The scan must read each word through the first mismatch or last and leave the entire range untouched. The sentinel, tail-test and shared-result trials retain those endpoints.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 3 / 210 / 40:40 |
| `baseline` | 3 / 210 / 40:40 |
| `break` | 11 / 1180 / 60:40 |
| `edge-scan-break-status-isolated` | 11 / 1180 / 60:40 |
| `edge-scan-result-conditional-isolated` | 9 / 720 / 52:40 |
| `edge-scan-status-and-order-isolated` | 5 / 510 / 44:40 |
| `edge-scan-success-break-isolated` | 11 / 1180 / 60:40 |
| `edge-scan-switch-isolated` | 5 / 215 / 48:40 |
| `entry` | 10 / 935 / 64:40 |
| `goto` | 5 / 225 / 40:40 |
| `result` | 12 / 845 / 60:40 |
| `sentinel` | 5 / 320 / 44:40 |
| `trial-checked-tail` | 12 / 1170 / 68:40 |
| `trial-common-result` | 5 / 225 / 40:40 |
| `trial-end-pointer` | 10 / 505 / 52:40 |
| `trial-step-conditional` | 4 / 220 / 40:40 |
| `trial-tail-test` | 11 / 1035 / 68:40 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p95diicx` | `sentinel` | not run: farm queue, cancelled after 2705 s |
| `p9etljdz` | `trial-end-pointer` | not run: farm queue, cancelled after 2705 s |

## func_8001782C

The target walks 64 words forward and fetches each destination word after the corresponding source word. The overlap and XOR forms retain the same per-word inputs. A direct mask changes the operation count and retains forward ordering even across overlapping ranges.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 7 / 65 / 52:52 |
| `baseline` | 7 / 65 / 52:52 |
| `mask` | 7 / 625 / 44:52 |
| `reversed` | 7 / 55 / 52:52 |
| `tail` | 12 / 305 / 60:52 |
| `trial-both-post` | 7 / 65 / 52:52 |
| `trial-const-source-post` | 7 / 625 / 44:52 |
| `trial-simple-post` | 8 / 635 / 44:52 |
| `trial-source-post` | 7 / 65 / 52:52 |
| `xor-assignment` | 7 / 245 / 44:52 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p960f84a` | `reversed` | not run: farm queue, cancelled after 2705 s |
| `p9etkgsh` | `trial-simple-post` | not run: farm queue, cancelled after 2706 s |

## func_800221E0

Triage only. The target lacks the explicit SVECTOR.pad store and reverses one address add. The lane still loads four bytes in pc_gte_lwc2 (src/pc/gte/gte.c:256), so dropping the pad store here introduces an unwritten halfword read on PC. The November 20 gtevz1 ruling depends on the narrower runtime load landing. The numeric-address route is refused. See docs/hard/hard-m7-ubfree1.md:17 and docs/hard/hard-m7-mainfresh1.md:26.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 2 / 210 / 380:380 |
| `baseline` | 10 / 250 / 380:380 |

## func_80027678

Triage only. The two isolated lines are the address load of the real game object Draw_timer_last. Substituting a fixed numeric address for that extern was refused November 4. The earlier timer-halfword form tied and removing the gap or splitting the masks regressed. See docs/hard/hard-m7-mainfresh1.md:27.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 2 / 205 / 500:500 |
| `baseline` | 32 / 355 / 500:500 |

## func_80031734

The target claims the first free slot, clears six fields and returns it. Plain retry forms changed free-slot control flow, calculated the bit mask earlier, and tried marking before clearing the first field. The early mask-load form is diagnostic only. A read carried across the slot clear solely for scheduling is refused under the November 2 ruling.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 3 / 65 / 120:120 |
| `baseline` | 3 / 65 / 120:120 |
| `explicit-postclear` | 10 / 125 / 120:120 |
| `mark-first` | 3 / 215 / 120:120 |
| `mask-load-first` | 13 / 100 / 120:120 |
| `trial-continue` | 3 / 65 / 120:120 |
| `trial-mask-before-clear` | 3 / 65 / 120:120 |
| `trial-mask-loop` | 18 / 1465 / 120:120 |
| `use-snapshot` | 16 / 675 / 112:120 |

Farm submissions. The scheduler recorded no start time for either seed.

| Job | Seed | Outcome |
| --- | --- | --- |
| `p94q6xjz` | `mark-first` | not run: farm queue, cancelled after 2705 s |
| `p9etiqmd` | `trial-continue` | not run: farm queue, cancelled after 2705 s |

## func_80060DB8

Triage only. The 172 B historical match reads the first two elements of the one three-byte Moji_scenario_short_list array as a halfword. D16 only covers two real adjacent byte objects in this case. D_800B5601 has no independent symbol. The split comparisons were historically 8 differing lines at 196/172 B. See docs/hard/hard-m7-bytepair3.md:8.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 9 / 635 / 180:172 |
| `baseline` | 9 / 630 / 180:172 |

## Moji_cmd_A5_aim_camera

Triage only. The guarded source links byte-identically when enabled alone. It passes an unset look[3] to Camera_move_start, which copies the fourth word to the camera block at +0x94, and retains a dead yaw assignment and one-use request pointer. The prior initialized fourth word gave 2 lines at 528/528 B with other issues still present. No downstream proof or permitted device resolves this shape. See docs/hard/hard-m7-ubmisc1.md:16 and docs/hard/hard-m7-mainfresh1.md:10.

| Form | Linked result |
| --- | --- |
| `baseline-isolated` | 0 / 0 / 528:528 (MATCH) |
| `baseline` | 22 / 110 / 528:528 |

## Reach-box form lint

| Form | Linked or build result |
| --- | --- |
| Wider centers and scalar probe fields written in place | `make check` stopped when the resulting main ELF had noncontiguous load segments |
| Wider x center and signed halfword locals for the three comparisons | MATCH, 604/604 B. The y and z centers still widened individually under form lint |
| Wider x, y and z centers with signed halfword locals for the three comparisons | MATCH, 604/604 B. `make check` passed, and form lint found zero PLAIN MATCHES and zero undocumented NEEDED variants |
| Cache either x bound | x0 changes 22 lines and x1 changes 18. Each shrinks 604 B to 596 B |
| Cache either z bound | z0 changes 19 lines and z1 changes 16. Each shrinks 604 B to 600 B |

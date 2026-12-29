# m7-nearcg1 r1 main FUNCTIONAL retries

Started at `4e2b63a80d1dfda393e0b648cb725c9782e05c6d` on lane4. Q35's two debug-text externs are documented in `ec26434b456c33d52ed755f666883396e50f9cd3`. Refreshed the expected objects before comparing. The figures are differing lines / score, built/target bytes, from `tools/diff.py FUNC --nonmatching` using linked address resolution and the effective per-file compiler settings. Trial source was compiled in isolated scratch. All seven rows remain FUNCTIONAL.

| Function | Best linked lead | Disposition |
|---|---|---|
| `func_8002DEEC` | Current form 6 / 125, 1248/1252. Guarded unsigned depth shift 14 / 935, 1232/1252, submitted as `p99ckc6b`. | FUNCTIONAL. The extra `ori` in the target fog-table address sequence is the known assembler gap. The [2026-10-25 ruling](../compiler.md#6-reproducing) declined the older assembler and patch. Reproduced the bold unsigned-depth follow-up. |
| `func_8001AEF0` | Reverb address snapshot 46 / 285, 1024/1024. Historical snapshot 13 / 110, 1024/1024. | FUNCTIONAL. This tip's diff displays some target address halves as immediates and the current halves as relocations, plus differing local text offsets. The bounded walkers also differ in the voice loop itself. The R3 overrun and address round-trip refusals still apply. |
| `func_8002466C` | Signed 16-bit u0 and v0, 6 / 145, 1340/1344, from 15 / 200, 1340/1344. | FUNCTIONAL. Both first UV reads reach the target registers in reverse instruction order. The clipped triangle allocation lacks the target's intermediate move. The pad-free VZ reads are covered by the [2026-11-20 GTE ruling](hard-m7-gtevz1.md#m7-gtevz1-gte-vertex-pad-retries). |
| `func_8002626C` | Post-tested triangle loop, signed 16-bit u0 and v0, 6 / 145, 1340/1344, from 17 / 305, 1344/1344. | FUNCTIONAL. The post-tested loop removes the early loop-test gap. The same UV load order and triangle allocation move remain as in its sibling. The GTE ruling covers unused upper VZ halves. |
| `func_8003AD14` | Historical separate early byte reads 35 / 682, 1080/1068. | FUNCTIONAL. Q34 (2026-11-10) treats `Stage_downtown_setup_request` and `Stage_city_hall_setup_request` as two objects. The target `lhu` spans them. The approved same-owner pair read does not cover this case. No retry. [Prior measurement](hard-m7-maincg2.md#m7-maincg2-r1-main-functional-retries) |
| `func_8002D50C` | Direct sprite V0 load from one base at offsets 8 and 16, 39 / 1075, 1168/1172. Submitted as `p9i0rmsf`; separate advanced-address form submitted as `p9fjyctl`. | FUNCTIONAL. The line RTPT uses all three unwritten vertex components in V2, beyond the scope of the GTE VZ ruling. Kept the existing defined zero vertex for line trials. The linked diff still differs in the sprite load and store order and in the line vertex setup. [Prior analysis](hard-m7-cgenmain1.md#unwritten-pads-rows-8002626c-8002466c-80029c18-8002d50c) |
| `func_800477A0` | Historical early-default selector 51 / 2855, 1084/1064. | FUNCTIONAL. The word at MATRIX +16 includes SDK padding beside `m[2][2]`. The [2026-11-10 pair-store ruling](../lane-rules-history.md) (`### M36`) excludes this padding. The later registered split rule requires proof and a permitted macro for the access. No retry. [Prior measurement](hard-m7-maincg2.md#m7-maincg2-r1-main-functional-retries) |

## Comparison details

The mixer target reads the slot access field at byte 0, the mode at byte 2 and the sequence at byte 4. The sequence cursor's final advance would reach byte 36 of the 32-byte table. Slot-index, byte-index and guarded pointer forms keep all accesses and cursor values in bounds. A single reverb address read reduces the linked gap from 49 / 395 to 46 / 285 on this tip. The branch and counter trials tied that result, and none came within 10 lines. [Earlier mixer measurements](hard-m7-maincg2.md#promotion-and-remaining-leads)

In both best grid forms, the compiler loads u1 into `t0` before u0 into `a0`. The target loads u0 first. Each byte load has a preceding `lui`, accounting for four diff lines. In the clipped triangle path, the compiler loads the arena cursor into `a1`. The target loads into `v0`, then moves it to `a1`. Keeping the tag helpers and the allocator as a PS1 byte address preserves the packet representation on PC. The `packetuv-link-to-one-past-packet` probe used typed word-pointer arithmetic without an established array owner. It is listed as a diagnostic and was excluded from the farm and promotion. The `boundary` probes tested the existing reload-block device where applicable, with no match.

## Farm searches

All submitted searches used a 1,500-second search, 1,800-second running deadline and a 2,700-second queue cutoff measured from farm submission with `--where any` (8 cores, 2G). The fog and effect forms had been queued without a run in [cgenmain1 r1](hard-m7-cgenmain1.md#follow-up-r1-farm-jobs). Both exact historical bold forms were reproduced locally before submission.

| Function | Form | Differing lines / score | Built/target bytes | Farm job | Result |
|---|---|---:|---|---|---|
| `func_8002DEEC` | Unsigned guarded depth | 14 / 935 | 1232/1252 | `p99ckc6b` | not run: farm queue |
| `func_8002D50C` | Separate advanced sprite address | 39 / 1560 | 1172/1172 | `p9fjyctl` | not run: farm queue |
| `func_8002D50C` | Sprite base plus fixed offsets | 39 / 1075 | 1168/1172 | `p9i0rmsf` | not run: farm queue |
| `func_8002466C` | Signed halfword u0 and v0 | 6 / 145 | 1340/1344 | `pdrreci0` | not run: farm queue |
| `func_8002626C` | Narrow A-corner UV and explicit allocation-address chain | 6 / 145 | 1340/1344 | `pdwcfics` | not run: farm queue |
| `func_8002466C` | Signed halfword u0 and unsigned byte v0 | 7 / 245 | 1344/1344 | `pdz9eyv5` | not run: farm queue |
| `func_8002626C` | Unsigned byte v0 and post-tested triangle loop | 7 / 245 | 1344/1344 | `pdze78r2` | not run: farm queue |

All seven jobs were cancelled while queued. Local job `j1636` verified the first three terminal outcomes, `j1640` completed the 720-order sweep of the first grid's wide locals, and `j1651` verified the four grid job outcomes. Each local job exited 0. The narrow-local probes timed out after 296 and 297 orders respectively, with a best result of 6 / 145 for each grid.

## Linked trial measurements

### `func_8002DEEC`

| Differing lines | Score | Built/target bytes | Forms |
|---:|---:|---:|---|
| 6 | 125 | 1248/1252 | `base` |
| 14 | 935 | 1232/1252 | `unsigned` |

### `func_8001AEF0`

| Differing lines | Score | Built/target bytes | Forms |
|---:|---:|---:|---|
| 46 | 285 | 1024/1024 | `snapshot` |
| 46 | 580 | 1020/1024 | `descending-offset-s32`, `descending-offset-u32` |
| 49 | 395 | 1028/1024 | `base` |
| 64 | 1361 | 1016/1024 | `owner-bytes-offset` |
| 65 | 1196 | 1016/1024 | `offset-byte-view` |
| 65 | 1420 | 1032/1024 | `owner-sequence-per-slot` |
| 70 | 1195 | 1016/1024 | `byte-view` |
| 70 | 1930 | 1016/1024 | `access-array-s32` |
| 70 | 2125 | 1016/1024 | `access-array-u32` |
| 71 | 1948 | 1000/1024 | `indexed` |
| 73 | 1775 | 1016/1024 | `split-stride-byte-view-sequence-end` |
| 74 | 1785 | 1016/1024 | `split-stride-byte-view-mode-end` |
| 83 | 583 | 1020/1024 | `owner-acc-continue`, `owner-two-continues`, `typed` |
| 84 | 878 | 1016/1024 | `countdown-s32`, `countdown-u32` |
| 85 | 778 | 1020/1024 | `offset-member`, `owner-member-offset` |
| 86 | 963 | 1020/1024 | `split-stride-member-sequence-count`, `split-stride-member-sequence-do` |
| 86 | 1338 | 1020/1024 | `owner-end-sentinel` |
| 87 | 968 | 1020/1024 | `split-stride-member-mode-count`, `split-stride-member-mode-do` |
| 88 | 998 | 1028/1024 | `offset-separate` |
| 95 | 1213 | 1020/1024 | `owner-member-descending` |
| 96 | 1129 | 1040/1024 | `split-stride-separate-sequence-do` |
| 97 | 1134 | 1040/1024 | `split-stride-separate-mode-do` |
| 97 | 1139 | 1040/1024 | `split-stride-separate-sequence-count` |
| 98 | 1144 | 1040/1024 | `split-stride-separate-mode-count` |
| 99 | 1553 | 1008/1024 | `access`, `mode` |
| 100 | 1261 | 1020/1024 | `split-stride-byte-view-sequence-count`, `split-stride-byte-view-sequence-do` |
| 101 | 1271 | 1020/1024 | `split-stride-byte-view-mode-count`, `split-stride-byte-view-mode-do` |
| 101 | 1733 | 1016/1024 | `split-stride-member-sequence-end` |
| 102 | 1738 | 1016/1024 | `split-stride-member-mode-end` |
| 103 | 1581 | 1024/1024 | `guarded-do` |
| 106 | 1646 | 1032/1024 | `guarded-for` |
| 107 | 1950 | 1012/1024 | `guarded-unroll-last` |
| 111 | 1811 | 1024/1024 | `owner-bytes-descending` |

### `func_8002466C`

| Differing lines | Score | Built/target bytes | Forms |
|---:|---:|---:|---|
| 15 | 200 | 1340/1344 | `base`, `declaration-by-axis`, `declaration-by-use`, `declaration-reverse-corner`, `declaration-uvb-first`, `group-load-axes`, `group-load-corners` |
| 15 | 200 | 1340/1344 | `group-top-then-side`, `ldv0`, `ordered-uv`, `packetuv-assigned-last-direct`, `packetuv-assigned-last-in-allocate`, `packetuv-link-to-end-of-packet`, `packetuv-link-to-one-past-packet` |
| 15 | 200 | 1340/1344 | `packetuv-load-u1-after-u3`, `packetuv-load-u1-after-v0`, `packetuv-load-u1-after-v1`, `packetuv-load-u2-after-0x190`, `packetuv-load-u2-after-0x191`, `packetuv-load-u3-after-0x190`, `packetuv-load-u3-after-0x191` |
| 15 | 200 | 1340/1344 | `packetuv-load-u3-after-0x192`, `packetuv-load-v0-after-u1`, `packetuv-load-v1-after-0x190`, `packetuv-load-v1-after-u3`, `state-edge-190+191+192+196`, `state-edge-190+191+192`, `state-edge-190+191+196` |
| 15 | 200 | 1340/1344 | `state-edge-190+191`, `state-edge-190+192+196`, `state-edge-190+192`, `state-edge-190+196`, `state-edge-190`, `state-edge-191+192+196`, `state-edge-191+192` |
| 15 | 200 | 1340/1344 | `state-edge-191+196`, `state-edge-191`, `state-edge-192+196`, `state-edge-192`, `state-edge-196`, `sweep-byte-u1`, `sweep-byte-v2` |
| 15 | 200 | 1340/1344 | `tri-view`, `triangle-continue`, `uv-means`, `uv-pairs` |
| 15 | 210 | 1340/1344 | `sweep-commute-u1`, `sweep-commute-v1` |
| 15 | 390 | 1340/1344 | `state-unsigned-u1-u3` |
| 16 | 215 | 1340/1344 | `sweep-commute-u0`, `sweep-commute-v0` |
| 16 | 300 | 1344/1344 | `sweep-byte-u3` |
| 16 | 400 | 1340/1344 | `state-unsigned-u0-u2`, `state-unsigned-v0-v1`, `state-unsigned-v2-v3` |
| 16 | 590 | 1340/1344 | `state-unsigned-v1-v3` |
| 17 | 225 | 1340/1344 | `packetuv-load-v0-after-0x190`, `packetuv-load-v0-after-v1` |
| 17 | 600 | 1340/1344 | `state-unsigned-u0-u1`, `state-unsigned-u2-u3`, `state-unsigned-v0-v2` |
| 19 | 250 | 1340/1344 | `group-load-right-left` |
| 19 | 325 | 1344/1344 | `sweep-byte-v0` |
| 20 | 325 | 1344/1344 | `packetuv-pointer-first` |
| 21 | 1780 | 1340/1344 | `group-AB-u32`, `group-CD-u32` |
| 22 | 260 | 1340/1344 | `sweep-commute-v3` |
| 22 | 265 | 1340/1344 | `sweep-commute-v2` |
| 23 | 340 | 1336/1344 | `triangle-next` |
| 28 | 320 | 1340/1344 | `group-AB-s16` |
| 30 | 350 | 1340/1344 | `sweep-byte-u0` |
| 30 | 520 | 1348/1344 | `group-AB-u16`, `group-AB-u8` |
| 31 | 435 | 1344/1344 | `sweep-byte-v3` |
| 31 | 445 | 1344/1344 | `sweep-byte-v1` |
| 33 | 430 | 1340/1344 | `state-u-far` |
| 36 | 595 | 1340/1344 | `state-u-bottom` |
| 37 | 490 | 1344/1344 | `sweep-byte-u2` |
| 38 | 605 | 1340/1344 | `state-u-near` |
| 38 | 615 | 1340/1344 | `state-u-near+u-bottom` |
| 40 | 1040 | 1340/1344 | `sweep-stores-0312` |
| 41 | 450 | 1340/1344 | `group-CD-s16` |
| 42 | 785 | 1340/1344 | `quad-view` |
| 42 | 905 | 1340/1344 | `sweep-stores-0231` |
| 42 | 1080 | 1340/1344 | `sweep-stores-3012` |
| 43 | 1050 | 1340/1344 | `sweep-stores-2103` |
| 43 | 1680 | 1340/1344 | `sweep-stores-3102` |
| 44 | 750 | 1352/1344 | `group-CD-u16`, `group-CD-u8` |
| 44 | 925 | 1340/1344 | `declaration-by-axis-v-first`, `declaration-by-use-v-first`, `declaration-reverse-corner-v-first`, `declaration-uvb-first-v-first`, `sweep-stores-1023`, `uv-v-first-triangle-continue`, `uv-v-first` |
| 44 | 940 | 1340/1344 | `sweep-stores-3021` |
| 44 | 1095 | 1340/1344 | `sweep-stores-2013` |
| 44 | 1835 | 1340/1344 | `state-u-near+v-far` |
| 45 | 1095 | 1340/1344 | `sweep-stores-0213` |
| 45 | 1470 | 1340/1344 | `sweep-stores-2310` |
| 45 | 2165 | 1340/1344 | `state-u-far+u-bottom+v-far` |
| 46 | 1475 | 1340/1344 | `sweep-stores-3210` |
| 46 | 1850 | 1340/1344 | `state-u-near+u-far+u-bottom+v-far`, `state-u-near+u-far+v-far` |
| 46 | 1930 | 1340/1344 | `state-u-far+u-bottom` |
| 47 | 960 | 1340/1344 | `sweep-stores-1203` |
| 47 | 975 | 1340/1344 | `sweep-stores-2031` |
| 47 | 1295 | 1340/1344 | `sweep-stores-2301` |
| 47 | 1830 | 1340/1344 | `state-u-far+v-far` |
| 47 | 1870 | 1340/1344 | `state-u-near+u-bottom+v-far` |
| 47 | 2155 | 1340/1344 | `sweep-commute-u2` |
| 47 | 2160 | 1340/1344 | `sweep-commute-u3` |
| 48 | 990 | 1340/1344 | `sweep-stores-0321` |
| 48 | 1300 | 1340/1344 | `sweep-stores-3201` |
| 48 | 1335 | 1340/1344 | `sweep-stores-1230` |
| 48 | 1745 | 1340/1344 | `sweep-stores-1302` |
| 49 | 1340 | 1340/1344 | `sweep-stores-3120` |
| 50 | 1360 | 1340/1344 | `sweep-stores-2130` |
| 50 | 1405 | 1340/1344 | `state-u-near+u-far+u-bottom` |
| 50 | 1465 | 1340/1344 | `state-u-bottom+v-far+v-bottom` |
| 50 | 1895 | 1340/1344 | `state-u-near+v-far+v-bottom` |
| 50 | 2975 | 1340/1344 | `group-left-then-right` |
| 51 | 1540 | 1348/1344 | `state-u-near+u-far+u-bottom+v-bottom` |
| 51 | 1970 | 1340/1344 | `group-v-first` |
| 51 | 2655 | 1348/1344 | `state-u-bottom+v-bottom` |
| 51 | 2870 | 1340/1344 | `group-right-then-left` |
| 51 | 3265 | 1340/1344 | `state-u-far+u-bottom+v-far+v-bottom` |
| 52 | 1065 | 1336/1344 | `uv-v-first-triangle-next` |
| 52 | 1350 | 1340/1344 | `state-v-far+v-bottom` |
| 52 | 1405 | 1340/1344 | `sweep-stores-1320` |
| 52 | 1880 | 1348/1344 | `state-u-far+u-bottom+v-bottom` |
| 52 | 2055 | 1340/1344 | `state-u-bottom+v-far` |
| 52 | 2180 | 1340/1344 | `sweep-stores-0132` |
| 52 | 3430 | 1340/1344 | `state-u-near+u-far+v-far+v-bottom` |
| 53 | 1935 | 1340/1344 | `state-u-far+v-far+v-bottom` |
| 53 | 2000 | 1348/1344 | `state-v-bottom` |
| 54 | 1650 | 1340/1344 | `state-u-near+u-far` |
| 54 | 2780 | 1340/1344 | `state-u-near+u-far+u-bottom+v-far+v-bottom` |
| 54 | 3085 | 1340/1344 | `group-u-first` |
| 54 | 3110 | 1340/1344 | `state-u-near+u-bottom+v-far+v-bottom` |
| 54 | 3260 | 1348/1344 | `state-u-near+u-far+v-bottom` |
| 54 | 3330 | 1348/1344 | `state-u-near+v-bottom` |
| 54 | 3335 | 1348/1344 | `state-u-far+v-bottom` |
| 55 | 3135 | 1348/1344 | `state-u-near+u-bottom+v-bottom` |
| 56 | 2040 | 1340/1344 | `state-v-far` |
| 56 | 2080 | 1340/1344 | `group-top-then-side-v-first` |
| 56 | 2375 | 1340/1344 | `sweep-stores-1032` |
| 74 | 1188 | 1348/1344 | `packetuv-pointer-then-next` |
| 87 | 1293 | 1348/1344 | `packetuv-allocate-old-address`, `packetuv-keep-after-link` |

### `func_8002626C`

| Differing lines | Score | Built/target bytes | Forms |
|---:|---:|---:|---|
| 7 | 245 | 1344/1344 | `u8-v0` |
| 15 | 200 | 1340/1344 | `group-load-axes`, `group-load-corners`, `group-top-then-side`, `packetuv-assigned-last-direct`, `packetuv-assigned-last-in-allocate`, `packetuv-link-to-end-of-packet`, `packetuv-link-to-one-past-packet` |
| 15 | 200 | 1340/1344 | `packetuv-load-u1-after-u3`, `packetuv-load-u1-after-v0`, `packetuv-load-u1-after-v1`, `packetuv-load-u2-after-0x190`, `packetuv-load-u2-after-0x191`, `packetuv-load-u3-after-0x190`, `packetuv-load-u3-after-0x191` |
| 15 | 200 | 1340/1344 | `packetuv-load-u3-after-0x192`, `packetuv-load-v0-after-u1`, `packetuv-load-v1-after-0x190`, `packetuv-load-v1-after-u3`, `sweep-triangle-do-while` |
| 17 | 225 | 1340/1344 | `packetuv-load-v0-after-0x190`, `packetuv-load-v0-after-v1` |
| 17 | 305 | 1344/1344 | `base`, `declaration-by-axis`, `declaration-by-use`, `declaration-reverse-corner`, `declaration-uvb-first`, `ldv0`, `ordered-uv` |
| 17 | 305 | 1344/1344 | `state-edge-190+191+192+196`, `state-edge-190+191+192`, `state-edge-190+191+196`, `state-edge-190+191`, `state-edge-190+192+196`, `state-edge-190+192`, `state-edge-190+196` |
| 17 | 305 | 1344/1344 | `state-edge-190`, `state-edge-191+192+196`, `state-edge-191+192`, `state-edge-191+196`, `state-edge-191`, `state-edge-192+196`, `state-edge-192` |
| 17 | 305 | 1344/1344 | `state-edge-196`, `sweep-byte-u1`, `sweep-byte-v2`, `tri-view`, `triangle-continue`, `uv-means`, `uv-pairs` |
| 17 | 315 | 1344/1344 | `sweep-commute-u1`, `sweep-commute-v1` |
| 17 | 495 | 1344/1344 | `state-unsigned-u1-u3` |
| 18 | 265 | 1340/1344 | `sweep-triangle-offset-for` |
| 18 | 320 | 1344/1344 | `sweep-commute-u0`, `sweep-commute-v0` |
| 18 | 405 | 1348/1344 | `sweep-byte-u3` |
| 18 | 505 | 1344/1344 | `state-unsigned-u0-u2`, `state-unsigned-v0-v1`, `state-unsigned-v2-v3` |
| 18 | 695 | 1344/1344 | `state-unsigned-v1-v3` |
| 19 | 250 | 1340/1344 | `group-load-right-left` |
| 19 | 705 | 1344/1344 | `state-unsigned-u0-u1`, `state-unsigned-u2-u3`, `state-unsigned-v0-v2` |
| 20 | 325 | 1344/1344 | `packetuv-pointer-first` |
| 21 | 430 | 1348/1344 | `sweep-byte-v0` |
| 21 | 1780 | 1340/1344 | `group-AB-u32`, `group-CD-u32` |
| 24 | 365 | 1344/1344 | `sweep-commute-v3` |
| 24 | 370 | 1344/1344 | `sweep-commute-v2` |
| 25 | 445 | 1340/1344 | `triangle-next` |
| 28 | 320 | 1340/1344 | `group-AB-s16` |
| 30 | 520 | 1348/1344 | `group-AB-u16`, `group-AB-u8` |
| 32 | 455 | 1344/1344 | `sweep-byte-u0` |
| 33 | 540 | 1348/1344 | `sweep-byte-v3` |
| 33 | 550 | 1348/1344 | `sweep-byte-v1` |
| 35 | 535 | 1344/1344 | `state-u-far` |
| 38 | 700 | 1344/1344 | `state-u-bottom` |
| 39 | 595 | 1348/1344 | `sweep-byte-u2` |
| 40 | 710 | 1344/1344 | `state-u-near` |
| 40 | 720 | 1344/1344 | `state-u-near+u-bottom` |
| 40 | 1105 | 1348/1344 | `sweep-triangle-equality` |
| 41 | 450 | 1340/1344 | `group-CD-s16` |
| 42 | 1145 | 1344/1344 | `sweep-stores-0312` |
| 44 | 750 | 1352/1344 | `group-CD-u16`, `group-CD-u8` |
| 44 | 890 | 1344/1344 | `quad-view` |
| 44 | 1010 | 1344/1344 | `sweep-stores-0231` |
| 44 | 1185 | 1344/1344 | `sweep-stores-3012` |
| 45 | 1155 | 1344/1344 | `sweep-stores-2103` |
| 45 | 1785 | 1344/1344 | `sweep-stores-3102` |
| 46 | 1030 | 1344/1344 | `declaration-by-axis-v-first`, `declaration-by-use-v-first`, `declaration-reverse-corner-v-first`, `declaration-uvb-first-v-first`, `sweep-stores-1023`, `uv-v-first-triangle-continue`, `uv-v-first` |
| 46 | 1045 | 1344/1344 | `sweep-stores-3021` |
| 46 | 1200 | 1344/1344 | `sweep-stores-2013` |
| 46 | 1940 | 1344/1344 | `state-u-near+v-far` |
| 47 | 1200 | 1344/1344 | `sweep-stores-0213` |
| 47 | 1575 | 1344/1344 | `sweep-stores-2310` |
| 47 | 2270 | 1344/1344 | `state-u-far+u-bottom+v-far` |
| 48 | 1580 | 1344/1344 | `sweep-stores-3210` |
| 48 | 1955 | 1344/1344 | `state-u-near+u-far+u-bottom+v-far`, `state-u-near+u-far+v-far` |
| 48 | 2035 | 1344/1344 | `state-u-far+u-bottom` |
| 49 | 1065 | 1344/1344 | `sweep-stores-1203` |
| 49 | 1080 | 1344/1344 | `sweep-stores-2031` |
| 49 | 1400 | 1344/1344 | `sweep-stores-2301` |
| 49 | 1935 | 1344/1344 | `state-u-far+v-far` |
| 49 | 1975 | 1344/1344 | `state-u-near+u-bottom+v-far` |
| 49 | 2260 | 1344/1344 | `sweep-commute-u2` |
| 49 | 2265 | 1344/1344 | `sweep-commute-u3` |
| 50 | 1095 | 1344/1344 | `sweep-stores-0321` |
| 50 | 1405 | 1344/1344 | `sweep-stores-3201` |
| 50 | 1440 | 1344/1344 | `sweep-stores-1230` |
| 50 | 1850 | 1344/1344 | `sweep-stores-1302` |
| 50 | 2975 | 1340/1344 | `group-left-then-right` |
| 51 | 1445 | 1344/1344 | `sweep-stores-3120` |
| 51 | 1970 | 1340/1344 | `group-v-first` |
| 51 | 2870 | 1340/1344 | `group-right-then-left` |
| 52 | 1465 | 1344/1344 | `sweep-stores-2130` |
| 52 | 1510 | 1344/1344 | `state-u-near+u-far+u-bottom` |
| 52 | 1570 | 1344/1344 | `state-u-bottom+v-far+v-bottom` |
| 52 | 2000 | 1344/1344 | `state-u-near+v-far+v-bottom` |
| 53 | 1645 | 1352/1344 | `state-u-near+u-far+u-bottom+v-bottom` |
| 53 | 2760 | 1352/1344 | `state-u-bottom+v-bottom` |
| 53 | 3370 | 1344/1344 | `state-u-far+u-bottom+v-far+v-bottom` |
| 54 | 1170 | 1340/1344 | `uv-v-first-triangle-next` |
| 54 | 1455 | 1344/1344 | `state-v-far+v-bottom` |
| 54 | 1510 | 1344/1344 | `sweep-stores-1320` |
| 54 | 1985 | 1352/1344 | `state-u-far+u-bottom+v-bottom` |
| 54 | 2160 | 1344/1344 | `state-u-bottom+v-far` |
| 54 | 2285 | 1344/1344 | `sweep-stores-0132` |
| 54 | 3085 | 1340/1344 | `group-u-first` |
| 54 | 3535 | 1344/1344 | `state-u-near+u-far+v-far+v-bottom` |
| 55 | 2040 | 1344/1344 | `state-u-far+v-far+v-bottom` |
| 55 | 2105 | 1352/1344 | `state-v-bottom` |
| 56 | 1755 | 1344/1344 | `state-u-near+u-far` |
| 56 | 2080 | 1340/1344 | `group-top-then-side-v-first` |
| 56 | 2885 | 1344/1344 | `state-u-near+u-far+u-bottom+v-far+v-bottom` |
| 56 | 3215 | 1344/1344 | `state-u-near+u-bottom+v-far+v-bottom` |
| 56 | 3365 | 1352/1344 | `state-u-near+u-far+v-bottom` |
| 56 | 3435 | 1352/1344 | `state-u-near+v-bottom` |
| 56 | 3440 | 1352/1344 | `state-u-far+v-bottom` |
| 57 | 3240 | 1352/1344 | `state-u-near+u-bottom+v-bottom` |
| 58 | 2145 | 1344/1344 | `state-v-far` |
| 58 | 2480 | 1344/1344 | `sweep-stores-1032` |
| 74 | 1188 | 1348/1344 | `packetuv-pointer-then-next` |
| 87 | 1293 | 1348/1344 | `packetuv-allocate-old-address`, `packetuv-keep-after-link` |

### `func_8002D50C`

| Differing lines | Score | Built/target bytes | Forms |
|---:|---:|---:|---|
| 39 | 1075 | 1168/1172 | `direct-base-offsets` |
| 39 | 1560 | 1172/1172 | `direct` |
| 40 | 1270 | 1168/1172 | `direct-same-base` |
| 46 | 2474 | 1176/1172 | `layout-record-members-mtc2` |
| 48 | 2282 | 1184/1172 | `layout-record-members-members` |
| 48 | 3275 | 1140/1172 | `line-direct` |
| 49 | 2243 | 1188/1172 | `layout-record-members-copy` |
| 62 | 4240 | 1196/1172 | `layout-record-copy-mtc2` |
| 64 | 3863 | 1204/1172 | `layout-record-copy-members` |
| 65 | 3768 | 1208/1172 | `layout-record-copy-copy` |
| 75 | 1198 | 1180/1172 | `base` |
| 79 | 3225 | 1192/1172 | `copy-components` |
| 91 | 3897 | 1208/1172 | `layout-copy-members-mtc2` |
| 93 | 3711 | 1216/1172 | `layout-copy-members-members` |
| 94 | 3666 | 1220/1172 | `layout-copy-members-copy` |
| 106 | 5603 | 1228/1172 | `layout-copy-copy-mtc2` |
| 107 | 2914 | 1184/1172 | `packed` |
| 108 | 5226 | 1236/1172 | `layout-copy-copy-members` |
| 109 | 5131 | 1240/1172 | `layout-copy-copy-copy` |
| 147 | 4756 | 1196/1172 | `packed-direct-sprite` |
| 149 | 4877 | 1200/1172 | `packed-stack-sprite` |

### Six-load sweep for `func_8002466C`

All permutations of the six initial loads (u0, v0, u1, v1, u2, u3) in the otherwise unchanged body. Each row gives the result of every permutation satisfying its ordering conditions.

| u0 before u1 | v0 before v1 | Forms | Differing lines | Score | Built/target bytes |
|---|---|---:|---:|---:|---|
| True | True | 180 | 15 | 200 | 1340/1344 |
| True | False | 180 | 17 | 225 | 1340/1344 |
| False | True | 180 | 30 | 350 | 1340/1344 |
| False | False | 180 | 19 | 250 | 1340/1344 |

### UV operand order and widths

A `commute` label names byte operands reversed in the selected sums. A `width` label gives the types of u1, v1, u0, v0 in that order.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `width-s32-s32-s16-s16`, `width-s32-s32-u8-s16` |
| `func_8002466C` | 7 | 245 | 1344/1344 | `width-s32-s32-s16-u8`, `width-s32-s32-u8-u8` |
| `func_8002466C` | 15 | 200 | 1340/1344 | `width-s16-s32-s32-s32`, `width-s16-s32-s16-s32`, `width-s16-s32-u8-s32`, `width-u8-s32-s32-s32`, `width-u8-s32-s16-s32`, `width-u8-s32-u8-s32` |
| `func_8002466C` | 15 | 205 | 1340/1344 | `commute-u0-u1`, `commute-v0-v1`, `commute-u1-u3`, `commute-v1-v3` |
| `func_8002466C` | 15 | 210 | 1340/1344 | `commute-u0-u1.v0-v1`, `commute-u0-u1.u1-u3`, `commute-u0-u1.v1-v3`, `commute-v0-v1.u1-u3`, `commute-v0-v1.v1-v3`, `commute-u1-u3.v1-v3` |
| `func_8002466C` | 15 | 215 | 1340/1344 | `commute-u0-u1.v0-v1.u1-u3`, `commute-u0-u1.v0-v1.v1-v3`, `commute-u0-u1.u1-u3.v1-v3`, `commute-v0-v1.u1-u3.v1-v3` |
| `func_8002466C` | 15 | 220 | 1340/1344 | `commute-u0-u1.v0-v1.u1-u3.v1-v3` |
| `func_8002466C` | 18 | 225 | 1340/1344 | `width-s32-s32-s32-s16`, `width-s16-s32-s32-s16`, `width-s16-s32-s16-s16`, `width-s16-s32-u8-s16`, `width-u8-s32-s32-s16`, `width-u8-s32-s16-s16` |
| `func_8002466C` | 18 | 225 | 1340/1344 | `width-u8-s32-u8-s16` |
| `func_8002466C` | 19 | 325 | 1344/1344 | `width-s32-s32-s32-u8`, `width-s16-s32-s32-u8`, `width-s16-s32-s16-u8`, `width-s16-s32-u8-u8`, `width-u8-s32-s32-u8`, `width-u8-s32-s16-u8` |
| `func_8002466C` | 19 | 325 | 1344/1344 | `width-u8-s32-u8-u8` |
| `func_8002466C` | 21 | 265 | 1340/1344 | `width-s32-s16-s16-s32`, `width-s32-s16-u8-s32` |
| `func_8002466C` | 22 | 365 | 1344/1344 | `width-s32-u8-s16-s32`, `width-s32-u8-u8-s32` |
| `func_8002466C` | 28 | 320 | 1340/1344 | `width-s32-s16-s32-s16`, `width-s16-s16-s32-s16`, `width-s16-s16-s16-s16`, `width-s16-s16-u8-s16`, `width-u8-s16-s32-s16`, `width-u8-s16-s16-s16` |
| `func_8002466C` | 28 | 320 | 1340/1344 | `width-u8-s16-u8-s16` |
| `func_8002466C` | 29 | 420 | 1344/1344 | `width-s32-s16-s32-u8`, `width-s32-u8-s32-s16`, `width-s16-s16-s32-u8`, `width-s16-s16-s16-u8`, `width-s16-s16-u8-u8`, `width-s16-u8-s32-s16` |
| `func_8002466C` | 29 | 420 | 1344/1344 | `width-s16-u8-s16-s16`, `width-s16-u8-u8-s16`, `width-u8-s16-s32-u8`, `width-u8-s16-s16-u8`, `width-u8-s16-u8-u8`, `width-u8-u8-s32-s16` |
| `func_8002466C` | 29 | 420 | 1344/1344 | `width-u8-u8-s16-s16`, `width-u8-u8-u8-s16` |
| `func_8002466C` | 30 | 345 | 1340/1344 | `width-s32-s16-s32-s32`, `width-s32-s16-s16-s16`, `width-s32-s16-u8-s16`, `width-s16-s16-s32-s32`, `width-s16-s16-s16-s32`, `width-s16-s16-u8-s32` |
| `func_8002466C` | 30 | 345 | 1340/1344 | `width-u8-s16-s32-s32`, `width-u8-s16-s16-s32`, `width-u8-s16-u8-s32` |
| `func_8002466C` | 30 | 350 | 1340/1344 | `width-s32-s32-s16-s32`, `width-s32-s32-u8-s32` |
| `func_8002466C` | 30 | 520 | 1348/1344 | `width-s32-u8-s32-u8`, `width-s16-u8-s32-u8`, `width-s16-u8-s16-u8`, `width-s16-u8-u8-u8`, `width-u8-u8-s32-u8`, `width-u8-u8-s16-u8` |
| `func_8002466C` | 30 | 520 | 1348/1344 | `width-u8-u8-u8-u8` |
| `func_8002466C` | 31 | 445 | 1344/1344 | `width-s32-s16-s16-u8`, `width-s32-s16-u8-u8`, `width-s32-u8-s32-s32`, `width-s32-u8-s16-s16`, `width-s32-u8-u8-s16`, `width-s16-u8-s32-s32` |
| `func_8002466C` | 31 | 445 | 1344/1344 | `width-s16-u8-s16-s32`, `width-s16-u8-u8-s32`, `width-u8-u8-s32-s32`, `width-u8-u8-s16-s32`, `width-u8-u8-u8-s32` |
| `func_8002466C` | 32 | 545 | 1348/1344 | `width-s32-u8-s16-u8`, `width-s32-u8-u8-u8` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `width-s32-s32-s16-s16`, `width-s32-s32-u8-s16` |
| `func_8002626C` | 7 | 245 | 1344/1344 | `width-s32-s32-s16-u8`, `width-s32-s32-u8-u8` |
| `func_8002626C` | 15 | 200 | 1340/1344 | `width-s16-s32-s32-s32`, `width-s16-s32-s16-s32`, `width-s16-s32-u8-s32`, `width-u8-s32-s32-s32`, `width-u8-s32-s16-s32`, `width-u8-s32-u8-s32` |
| `func_8002626C` | 15 | 205 | 1340/1344 | `commute-u0-u1`, `commute-v0-v1`, `commute-u1-u3`, `commute-v1-v3` |
| `func_8002626C` | 15 | 210 | 1340/1344 | `commute-u0-u1.v0-v1`, `commute-u0-u1.u1-u3`, `commute-u0-u1.v1-v3`, `commute-v0-v1.u1-u3`, `commute-v0-v1.v1-v3`, `commute-u1-u3.v1-v3` |
| `func_8002626C` | 15 | 215 | 1340/1344 | `commute-u0-u1.v0-v1.u1-u3`, `commute-u0-u1.v0-v1.v1-v3`, `commute-u0-u1.u1-u3.v1-v3`, `commute-v0-v1.u1-u3.v1-v3` |
| `func_8002626C` | 15 | 220 | 1340/1344 | `commute-u0-u1.v0-v1.u1-u3.v1-v3` |
| `func_8002626C` | 18 | 225 | 1340/1344 | `width-s32-s32-s32-s16`, `width-s16-s32-s32-s16`, `width-s16-s32-s16-s16`, `width-s16-s32-u8-s16`, `width-u8-s32-s32-s16`, `width-u8-s32-s16-s16` |
| `func_8002626C` | 18 | 225 | 1340/1344 | `width-u8-s32-u8-s16` |
| `func_8002626C` | 19 | 325 | 1344/1344 | `width-s32-s32-s32-u8`, `width-s16-s32-s32-u8`, `width-s16-s32-s16-u8`, `width-s16-s32-u8-u8`, `width-u8-s32-s32-u8`, `width-u8-s32-s16-u8` |
| `func_8002626C` | 19 | 325 | 1344/1344 | `width-u8-s32-u8-u8` |
| `func_8002626C` | 21 | 265 | 1340/1344 | `width-s32-s16-s16-s32`, `width-s32-s16-u8-s32` |
| `func_8002626C` | 22 | 365 | 1344/1344 | `width-s32-u8-s16-s32`, `width-s32-u8-u8-s32` |
| `func_8002626C` | 28 | 320 | 1340/1344 | `width-s32-s16-s32-s16`, `width-s16-s16-s32-s16`, `width-s16-s16-s16-s16`, `width-s16-s16-u8-s16`, `width-u8-s16-s32-s16`, `width-u8-s16-s16-s16` |
| `func_8002626C` | 28 | 320 | 1340/1344 | `width-u8-s16-u8-s16` |
| `func_8002626C` | 29 | 420 | 1344/1344 | `width-s32-s16-s32-u8`, `width-s32-u8-s32-s16`, `width-s16-s16-s32-u8`, `width-s16-s16-s16-u8`, `width-s16-s16-u8-u8`, `width-s16-u8-s32-s16` |
| `func_8002626C` | 29 | 420 | 1344/1344 | `width-s16-u8-s16-s16`, `width-s16-u8-u8-s16`, `width-u8-s16-s32-u8`, `width-u8-s16-s16-u8`, `width-u8-s16-u8-u8`, `width-u8-u8-s32-s16` |
| `func_8002626C` | 29 | 420 | 1344/1344 | `width-u8-u8-s16-s16`, `width-u8-u8-u8-s16` |
| `func_8002626C` | 30 | 345 | 1340/1344 | `width-s32-s16-s32-s32`, `width-s32-s16-s16-s16`, `width-s32-s16-u8-s16`, `width-s16-s16-s32-s32`, `width-s16-s16-s16-s32`, `width-s16-s16-u8-s32` |
| `func_8002626C` | 30 | 345 | 1340/1344 | `width-u8-s16-s32-s32`, `width-u8-s16-s16-s32`, `width-u8-s16-u8-s32` |
| `func_8002626C` | 30 | 350 | 1340/1344 | `width-s32-s32-s16-s32`, `width-s32-s32-u8-s32` |
| `func_8002626C` | 30 | 520 | 1348/1344 | `width-s32-u8-s32-u8`, `width-s16-u8-s32-u8`, `width-s16-u8-s16-u8`, `width-s16-u8-u8-u8`, `width-u8-u8-s32-u8`, `width-u8-u8-s16-u8` |
| `func_8002626C` | 30 | 520 | 1348/1344 | `width-u8-u8-u8-u8` |
| `func_8002626C` | 31 | 445 | 1344/1344 | `width-s32-s16-s16-u8`, `width-s32-s16-u8-u8`, `width-s32-u8-s32-s32`, `width-s32-u8-s16-s16`, `width-s32-u8-u8-s16`, `width-s16-u8-s32-s32` |
| `func_8002626C` | 31 | 445 | 1344/1344 | `width-s16-u8-s16-s32`, `width-s16-u8-u8-s32`, `width-u8-u8-s32-s32`, `width-u8-u8-s16-s32`, `width-u8-u8-u8-s32` |
| `func_8002626C` | 32 | 545 | 1348/1344 | `width-s32-u8-s16-u8`, `width-s32-u8-u8-u8` |

### UV order and midpoint combinations

Both A-corner bytes start as s16. The six digits select the order of u0, v0, u1, v1, u2, u3. The final digits select commutation in the top and left U midpoint expressions.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `signed-a`, `signed-a-210345-00`, `signed-a-201345-00`, `signed-a-021345-00`, `signed-a-013245-00`, `signed-a-312045-00` |
| `func_8002466C` | 6 | 145 | 1340/1344 | `signed-a-213045-00`, `signed-a-013254-00` |
| `func_8002466C` | 7 | 155 | 1340/1344 | `signed-a-012345-01`, `signed-a-012345-10`, `signed-a-210345-01`, `signed-a-210345-10`, `signed-a-201345-01`, `signed-a-201345-10` |
| `func_8002466C` | 7 | 155 | 1340/1344 | `signed-a-021345-01`, `signed-a-021345-10`, `signed-a-013245-01`, `signed-a-013245-10`, `signed-a-312045-01`, `signed-a-312045-10` |
| `func_8002466C` | 7 | 155 | 1340/1344 | `signed-a-213045-01`, `signed-a-213045-10`, `signed-a-013254-01`, `signed-a-013254-10` |
| `func_8002466C` | 8 | 165 | 1340/1344 | `signed-a-012345-11`, `signed-a-210345-11`, `signed-a-201345-11`, `signed-a-021345-11`, `signed-a-013245-11`, `signed-a-312045-11` |
| `func_8002466C` | 8 | 165 | 1340/1344 | `signed-a-213045-11`, `signed-a-013254-11` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `signed-a`, `signed-a-210345-00`, `signed-a-201345-00`, `signed-a-021345-00`, `signed-a-013245-00`, `signed-a-312045-00` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `signed-a-213045-00`, `signed-a-013254-00` |
| `func_8002626C` | 7 | 155 | 1340/1344 | `signed-a-012345-01`, `signed-a-012345-10`, `signed-a-210345-01`, `signed-a-210345-10`, `signed-a-201345-01`, `signed-a-201345-10` |
| `func_8002626C` | 7 | 155 | 1340/1344 | `signed-a-021345-01`, `signed-a-021345-10`, `signed-a-013245-01`, `signed-a-013245-10`, `signed-a-312045-01`, `signed-a-312045-10` |
| `func_8002626C` | 7 | 155 | 1340/1344 | `signed-a-213045-01`, `signed-a-213045-10`, `signed-a-013254-01`, `signed-a-013254-10` |
| `func_8002626C` | 8 | 165 | 1340/1344 | `signed-a-012345-11`, `signed-a-210345-11`, `signed-a-201345-11`, `signed-a-021345-11`, `signed-a-013245-11`, `signed-a-312045-11` |
| `func_8002626C` | 8 | 165 | 1340/1344 | `signed-a-213045-11`, `signed-a-013254-11` |

### Retained UV midpoints

Each label gives the midpoint set, temporary type and whether the store uses a separate assignment or an assignment expression. The byte inputs are in [0, 255] and the retained averages fit all three tested types.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `top-s32-local`, `top-s32-assignment`, `top-s16-local`, `top-s16-assignment`, `left-s32-local`, `left-s32-assignment` |
| `func_8002466C` | 6 | 145 | 1340/1344 | `top-bottom-s32-local`, `top-bottom-s32-assignment`, `top-bottom-s16-local`, `top-bottom-s16-assignment`, `left-v-right-v-s32-local`, `left-v-right-v-s32-assignment` |
| `func_8002466C` | 6 | 145 | 1340/1344 | `left-v-right-v-s16-local`, `left-v-right-v-s16-assignment`, `top-left-v-s32-local`, `top-left-v-s32-assignment`, `top-left-v-s16-local`, `top-left-v-s16-assignment` |
| `func_8002466C` | 6 | 145 | 1340/1344 | `top-bottom-left-v-right-v-s32-local`, `top-bottom-left-v-right-v-s32-assignment`, `top-bottom-left-v-right-v-s16-local`, `top-bottom-left-v-right-v-s16-assignment` |
| `func_8002466C` | 7 | 345 | 1340/1344 | `top-u8-local`, `top-u8-assignment` |
| `func_8002466C` | 35 | 595 | 1340/1344 | `left-s16-local`, `left-s16-assignment`, `left-u8-local`, `left-u8-assignment` |
| `func_8002466C` | 46 | 1925 | 1340/1344 | `top-bottom-u8-local`, `top-bottom-u8-assignment` |
| `func_8002466C` | 52 | 1580 | 1340/1344 | `left-v-right-v-u8-local`, `left-v-right-v-u8-assignment` |
| `func_8002466C` | 53 | 2185 | 1340/1344 | `top-left-v-u8-local`, `top-left-v-u8-assignment` |
| `func_8002466C` | 59 | 3425 | 1340/1344 | `top-bottom-left-v-right-v-u8-local`, `top-bottom-left-v-right-v-u8-assignment` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `top-s32-local`, `top-s32-assignment`, `top-s16-local`, `top-s16-assignment`, `left-s32-local`, `left-s32-assignment` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `top-bottom-s32-local`, `top-bottom-s32-assignment`, `top-bottom-s16-local`, `top-bottom-s16-assignment`, `left-v-right-v-s32-local`, `left-v-right-v-s32-assignment` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `left-v-right-v-s16-local`, `left-v-right-v-s16-assignment`, `top-left-v-s32-local`, `top-left-v-s32-assignment`, `top-left-v-s16-local`, `top-left-v-s16-assignment` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `top-bottom-left-v-right-v-s32-local`, `top-bottom-left-v-right-v-s32-assignment`, `top-bottom-left-v-right-v-s16-local`, `top-bottom-left-v-right-v-s16-assignment` |
| `func_8002626C` | 7 | 345 | 1340/1344 | `top-u8-local`, `top-u8-assignment` |
| `func_8002626C` | 35 | 595 | 1340/1344 | `left-s16-local`, `left-s16-assignment`, `left-u8-local`, `left-u8-assignment` |
| `func_8002626C` | 46 | 1925 | 1340/1344 | `top-bottom-u8-local`, `top-bottom-u8-assignment` |
| `func_8002626C` | 52 | 1580 | 1340/1344 | `left-v-right-v-u8-local`, `left-v-right-v-u8-assignment` |
| `func_8002626C` | 53 | 2185 | 1340/1344 | `top-left-v-u8-local`, `top-left-v-u8-assignment` |
| `func_8002626C` | 59 | 3425 | 1340/1344 | `top-bottom-left-v-right-v-u8-local`, `top-bottom-left-v-right-v-u8-assignment` |

### Triangle allocation expressions

The allocator slot remains a 32-bit PS1 byte address. The boundary trials wrap named allocation statements in a nonempty do-while. A byte match using a device would need the corresponding FAKEMATCH ruling.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `address-chain`, `allocate-chain`, `return-pointer-word`, `typed-top` |
| `func_8002466C` | 15 | 535 | 1344/1344 | `boundary-reserve`, `boundary-old-address-reserve`, `boundary-reserve-pointer` |
| `func_8002466C` | 21 | 925 | 1344/1344 | `boundary-after-load`, `boundary-old-address`, `boundary-load-old-address` |
| `func_8002466C` | 22 | 730 | 1344/1344 | `boundary-pointer` |
| `func_8002466C` | 89 | 1258 | 1348/1344 | `current-mutation`, `allocate-next` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `address-chain`, `allocate-chain`, `return-pointer-word`, `typed-top` |
| `func_8002626C` | 15 | 535 | 1344/1344 | `boundary-reserve`, `boundary-old-address-reserve`, `boundary-reserve-pointer` |
| `func_8002626C` | 21 | 925 | 1344/1344 | `boundary-after-load`, `boundary-old-address`, `boundary-load-old-address` |
| `func_8002626C` | 22 | 730 | 1344/1344 | `boundary-pointer` |
| `func_8002626C` | 89 | 1258 | 1348/1344 | `current-mutation`, `allocate-next` |

### Quad and triangle allocation order

The qalloc and talloc labels identify the changed loop. The draft local-allocated-address form and two triangle word variants failed to compile. See corrected measurements below.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `qalloc-pointer-after-store` |
| `func_8002466C` | 13 | 375 | 1340/1344 | `talloc-pointer-after-read` |
| `func_8002466C` | 14 | 285 | 1336/1344 | `talloc-late-kept-address`, `talloc-pointer-after-store` |
| `func_8002466C` | 33 | 1215 | 1344/1344 | `qalloc-word-only`, `qalloc-word-early-link` |
| `func_8002466C` | 34 | 730 | 1332/1344 | `qalloc-pointer-after-read` |
| `func_8002466C` | 71 | 1100 | 1336/1344 | `qalloc-late-kept-address` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `qalloc-pointer-after-store`, `talloc-word-only`, `talloc-word-early-link` |
| `func_8002626C` | 13 | 375 | 1340/1344 | `talloc-pointer-after-read` |
| `func_8002626C` | 14 | 285 | 1336/1344 | `talloc-late-kept-address`, `talloc-pointer-after-store` |
| `func_8002626C` | 33 | 1215 | 1344/1344 | `qalloc-word-only`, `qalloc-word-early-link` |
| `func_8002626C` | 34 | 730 | 1332/1344 | `qalloc-pointer-after-read` |
| `func_8002626C` | 71 | 1100 | 1336/1344 | `qalloc-late-kept-address` |
| `func_8002466C` | compile error | | | `qalloc-local-allocated-address`, `talloc-word-only`, `talloc-word-early-link`, `talloc-local-allocated-address` |
| `func_8002626C` | compile error | | | `qalloc-local-allocated-address`, `talloc-local-allocated-address` |

### UV reload-block probes

Wrap the named one, two or three initial UV loads in a single-statement do-while boundary. The prefix gives the A-corner widths used for the probe.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 8 | 395 | 1340/1344 | `s16-u0` |
| `func_8002466C` | 9 | 495 | 1344/1344 | `u8-u0` |
| `func_8002466C` | 10 | 415 | 1340/1344 | `s16-v0`, `s16-u0-v0` |
| `func_8002466C` | 11 | 515 | 1344/1344 | `u8-v0`, `u8-u0-v0` |
| `func_8002466C` | 36 | 635 | 1340/1344 | `s16-u1-v1`, `s16-u0-u1-v1`, `s16-v0-u1-v1` |
| `func_8002466C` | 37 | 645 | 1340/1344 | `s16-v1`, `s16-u0-v1`, `s16-v0-v1`, `s16-u0-v0-v1` |
| `func_8002466C` | 37 | 735 | 1344/1344 | `u8-u1-v1`, `u8-u0-u1-v1`, `u8-v0-u1-v1` |
| `func_8002466C` | 38 | 655 | 1340/1344 | `s16-u1-u2`, `s16-u1-u3`, `s16-u0-u1-u2`, `s16-u0-u1-u3`, `s16-v0-u1-u2`, `s16-v0-u1-u3` |
| `func_8002466C` | 38 | 655 | 1340/1344 | `s16-u1-v1-u2`, `s16-u1-v1-u3`, `s16-u1-u2-u3` |
| `func_8002466C` | 38 | 745 | 1344/1344 | `u8-v1`, `u8-u0-v1`, `u8-v0-v1`, `u8-u0-v0-v1` |
| `func_8002466C` | 39 | 665 | 1340/1344 | `s16-v1-u2`, `s16-v1-u3`, `s16-u0-v1-u2`, `s16-u0-v1-u3`, `s16-v0-v1-u2`, `s16-v0-v1-u3` |
| `func_8002466C` | 39 | 665 | 1340/1344 | `s16-v1-u2-u3` |
| `func_8002466C` | 39 | 755 | 1344/1344 | `u8-u1-u2`, `u8-u1-u3`, `u8-u0-u1-u2`, `u8-u0-u1-u3`, `u8-v0-u1-u2`, `u8-v0-u1-u3` |
| `func_8002466C` | 39 | 755 | 1344/1344 | `u8-u1-v1-u2`, `u8-u1-v1-u3`, `u8-u1-u2-u3` |
| `func_8002466C` | 40 | 675 | 1340/1344 | `s16-u1`, `s16-u0-u1` |
| `func_8002466C` | 40 | 765 | 1344/1344 | `u8-v1-u2`, `u8-v1-u3`, `u8-u0-v1-u2`, `u8-u0-v1-u3`, `u8-v0-v1-u2`, `u8-v0-v1-u3` |
| `func_8002466C` | 40 | 765 | 1344/1344 | `u8-v1-u2-u3` |
| `func_8002466C` | 41 | 700 | 1340/1344 | `s16-v0-u1`, `s16-u0-v0-u1` |
| `func_8002466C` | 41 | 775 | 1344/1344 | `u8-u1`, `u8-u0-u1` |
| `func_8002466C` | 42 | 800 | 1344/1344 | `u8-v0-u1`, `u8-u0-v0-u1` |
| `func_8002466C` | 43 | 715 | 1340/1344 | `s16-u2`, `s16-u3`, `s16-u0-u2`, `s16-u0-u3`, `s16-v0-u2`, `s16-v0-u3` |
| `func_8002466C` | 43 | 715 | 1340/1344 | `s16-u2-u3`, `s16-u0-v0-u2`, `s16-u0-v0-u3`, `s16-u0-u2-u3`, `s16-v0-u2-u3` |
| `func_8002466C` | 44 | 815 | 1344/1344 | `u8-u2`, `u8-u3`, `u8-u0-u2`, `u8-u0-u3`, `u8-v0-u2`, `u8-v0-u3` |
| `func_8002466C` | 44 | 815 | 1344/1344 | `u8-u2-u3`, `u8-u0-v0-u2`, `u8-u0-v0-u3`, `u8-u0-u2-u3`, `u8-v0-u2-u3` |
| `func_8002626C` | 8 | 395 | 1340/1344 | `s16-u0` |
| `func_8002626C` | 9 | 495 | 1344/1344 | `u8-u0` |
| `func_8002626C` | 10 | 415 | 1340/1344 | `s16-v0`, `s16-u0-v0` |
| `func_8002626C` | 11 | 515 | 1344/1344 | `u8-v0`, `u8-u0-v0` |
| `func_8002626C` | 36 | 635 | 1340/1344 | `s16-u1-v1`, `s16-u0-u1-v1`, `s16-v0-u1-v1` |
| `func_8002626C` | 37 | 645 | 1340/1344 | `s16-v1`, `s16-u0-v1`, `s16-v0-v1`, `s16-u0-v0-v1` |
| `func_8002626C` | 37 | 735 | 1344/1344 | `u8-u1-v1`, `u8-u0-u1-v1`, `u8-v0-u1-v1` |
| `func_8002626C` | 38 | 655 | 1340/1344 | `s16-u1-u2`, `s16-u1-u3`, `s16-u0-u1-u2`, `s16-u0-u1-u3`, `s16-v0-u1-u2`, `s16-v0-u1-u3` |
| `func_8002626C` | 38 | 655 | 1340/1344 | `s16-u1-v1-u2`, `s16-u1-v1-u3`, `s16-u1-u2-u3` |
| `func_8002626C` | 38 | 745 | 1344/1344 | `u8-v1`, `u8-u0-v1`, `u8-v0-v1`, `u8-u0-v0-v1` |
| `func_8002626C` | 39 | 665 | 1340/1344 | `s16-v1-u2`, `s16-v1-u3`, `s16-u0-v1-u2`, `s16-u0-v1-u3`, `s16-v0-v1-u2`, `s16-v0-v1-u3` |
| `func_8002626C` | 39 | 665 | 1340/1344 | `s16-v1-u2-u3` |
| `func_8002626C` | 39 | 755 | 1344/1344 | `u8-u1-u2`, `u8-u1-u3`, `u8-u0-u1-u2`, `u8-u0-u1-u3`, `u8-v0-u1-u2`, `u8-v0-u1-u3` |
| `func_8002626C` | 39 | 755 | 1344/1344 | `u8-u1-v1-u2`, `u8-u1-v1-u3`, `u8-u1-u2-u3` |
| `func_8002626C` | 40 | 675 | 1340/1344 | `s16-u1`, `s16-u0-u1` |
| `func_8002626C` | 40 | 765 | 1344/1344 | `u8-v1-u2`, `u8-v1-u3`, `u8-u0-v1-u2`, `u8-u0-v1-u3`, `u8-v0-v1-u2`, `u8-v0-v1-u3` |
| `func_8002626C` | 40 | 765 | 1344/1344 | `u8-v1-u2-u3` |
| `func_8002626C` | 41 | 700 | 1340/1344 | `s16-v0-u1`, `s16-u0-v0-u1` |
| `func_8002626C` | 41 | 775 | 1344/1344 | `u8-u1`, `u8-u0-u1` |
| `func_8002626C` | 42 | 800 | 1344/1344 | `u8-v0-u1`, `u8-u0-v0-u1` |
| `func_8002626C` | 43 | 715 | 1340/1344 | `s16-u2`, `s16-u3`, `s16-u0-u2`, `s16-u0-u3`, `s16-v0-u2`, `s16-v0-u3` |
| `func_8002626C` | 43 | 715 | 1340/1344 | `s16-u2-u3`, `s16-u0-v0-u2`, `s16-u0-v0-u3`, `s16-u0-u2-u3`, `s16-v0-u2-u3` |
| `func_8002626C` | 44 | 815 | 1344/1344 | `u8-u2`, `u8-u3`, `u8-u0-u2`, `u8-u0-u3`, `u8-v0-u2`, `u8-v0-u3` |
| `func_8002626C` | 44 | 815 | 1344/1344 | `u8-u2-u3`, `u8-u0-v0-u2`, `u8-u0-v0-u3`, `u8-u0-u2-u3`, `u8-v0-u2-u3` |

### Unsigned width and far-corner probes

The width label gives u0, v0, u1 and v1 types in order. The far label changes the named far-corner bytes while preserving two signed halfword A-corner locals.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `width-u16-s16-s32-s32`, `far-s16-u3`, `far-s16-v2`, `far-u16-v2`, `far-u8-v2` |
| `func_8002466C` | 7 | 245 | 1344/1344 | `width-s16-u16-s32-s32`, `width-u16-u16-s32-s32`, `far-u16-u3`, `far-u8-u3` |
| `func_8002466C` | 9 | 745 | 1340/1344 | `width-s16-s16-s32-u32`, `width-s16-s16-u32-s32`, `width-u16-s16-s32-u32`, `width-u16-s16-u32-s32`, `far-u32-u2`, `far-u32-u3` |
| `func_8002466C` | 9 | 745 | 1340/1344 | `far-u32-v2`, `far-u32-v3` |
| `func_8002466C` | 10 | 845 | 1344/1344 | `width-s16-u16-s32-u32`, `width-s16-u16-u32-s32`, `width-u16-u16-s32-u32`, `width-u16-u16-u32-s32` |
| `func_8002466C` | 10 | 945 | 1340/1344 | `far-u32-u2-u3`, `far-u32-v2-v3` |
| `func_8002466C` | 12 | 1345 | 1340/1344 | `width-s16-s16-u32-u32`, `width-u16-s16-u32-u32` |
| `func_8002466C` | 13 | 1445 | 1344/1344 | `width-s16-u16-u32-u32`, `width-u16-u16-u32-u32` |
| `func_8002466C` | 14 | 1745 | 1340/1344 | `far-u32-u2-v2-u3-v3` |
| `func_8002466C` | 17 | 235 | 1340/1344 | `far-s16-v3`, `far-s16-v2-v3` |
| `func_8002466C` | 18 | 335 | 1344/1344 | `far-u16-v3`, `far-u16-v2-v3`, `far-u8-v3`, `far-u8-v2-v3` |
| `func_8002466C` | 20 | 250 | 1340/1344 | `far-s16-u2`, `far-s16-u2-u3` |
| `func_8002466C` | 21 | 350 | 1344/1344 | `far-u16-u2`, `far-u8-u2` |
| `func_8002466C` | 22 | 450 | 1348/1344 | `far-u16-u2-u3`, `far-u8-u2-u3` |
| `func_8002466C` | 26 | 310 | 1340/1344 | `far-s16-u2-v2-u3-v3` |
| `func_8002466C` | 29 | 610 | 1352/1344 | `far-u16-u2-v2-u3-v3`, `far-u8-u2-v2-u3-v3` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `width-u16-s16-s32-s32`, `far-s16-u3`, `far-s16-v2`, `far-u16-v2`, `far-u8-v2` |
| `func_8002626C` | 7 | 245 | 1344/1344 | `width-s16-u16-s32-s32`, `width-u16-u16-s32-s32`, `far-u16-u3`, `far-u8-u3` |
| `func_8002626C` | 9 | 745 | 1340/1344 | `width-s16-s16-s32-u32`, `width-s16-s16-u32-s32`, `width-u16-s16-s32-u32`, `width-u16-s16-u32-s32`, `far-u32-u2`, `far-u32-u3` |
| `func_8002626C` | 9 | 745 | 1340/1344 | `far-u32-v2`, `far-u32-v3` |
| `func_8002626C` | 10 | 845 | 1344/1344 | `width-s16-u16-s32-u32`, `width-s16-u16-u32-s32`, `width-u16-u16-s32-u32`, `width-u16-u16-u32-s32` |
| `func_8002626C` | 10 | 945 | 1340/1344 | `far-u32-u2-u3`, `far-u32-v2-v3` |
| `func_8002626C` | 12 | 1345 | 1340/1344 | `width-s16-s16-u32-u32`, `width-u16-s16-u32-u32` |
| `func_8002626C` | 13 | 1445 | 1344/1344 | `width-s16-u16-u32-u32`, `width-u16-u16-u32-u32` |
| `func_8002626C` | 14 | 1745 | 1340/1344 | `far-u32-u2-v2-u3-v3` |
| `func_8002626C` | 17 | 235 | 1340/1344 | `far-s16-v3`, `far-s16-v2-v3` |
| `func_8002626C` | 18 | 335 | 1344/1344 | `far-u16-v3`, `far-u16-v2-v3`, `far-u8-v3`, `far-u8-v2-v3` |
| `func_8002626C` | 20 | 250 | 1340/1344 | `far-s16-u2`, `far-s16-u2-u3` |
| `func_8002626C` | 21 | 350 | 1344/1344 | `far-u16-u2`, `far-u8-u2` |
| `func_8002626C` | 22 | 450 | 1348/1344 | `far-u16-u2-u3`, `far-u8-u2-u3` |
| `func_8002626C` | 26 | 310 | 1340/1344 | `far-s16-u2-v2-u3-v3` |
| `func_8002626C` | 29 | 610 | 1352/1344 | `far-u16-u2-v2-u3-v3`, `far-u8-u2-v2-u3-v3` |

### Hoisted C89 allocator declaration

Declares the next-packet address at function entry for the two remaining quad allocation forms.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 33 | 1215 | 1344/1344 | `qalloc-local-allocated-address` |
| `func_8002626C` | 33 | 1215 | 1344/1344 | `qalloc-local-allocated-address` |

### Retained UV sums

Retain each named sum before halving, with a local or an assignment expression. All sums are in [0, 510]. The central UV uses the same integer rounding.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `top-s32-assignment`, `top-s32-local`, `bottom-s32-assignment`, `bottom-s32-local`, `top.bottom-s32-assignment`, `top.bottom-s32-local` |
| `func_8002466C` | 6 | 145 | 1340/1344 | `left-v.right-v-s32-assignment`, `left-v.right-v-s32-local`, `top.bottom.left-v.right-v-s32-assignment`, `top.bottom.left-v.right-v-s32-local` |
| `func_8002466C` | 7 | 345 | 1340/1344 | `bottom-s16-assignment`, `bottom-s16-local`, `bottom-u16-local` |
| `func_8002466C` | 18 | 990 | 1340/1344 | `top.bottom.left-v.right-v-s16-assignment`, `top.bottom.left-v.right-v-s16-local`, `top.bottom.left-v.right-v-u16-local` |
| `func_8002466C` | 19 | 425 | 1340/1344 | `top-s16-assignment`, `top-s16-local`, `top-u16-local` |
| `func_8002466C` | 19 | 615 | 1340/1344 | `top.bottom-s16-assignment`, `top.bottom-s16-local`, `top.bottom-u16-local` |
| `func_8002466C` | 30 | 730 | 1340/1344 | `left-v.right-v-s16-assignment`, `left-v.right-v-s16-local`, `left-v.right-v-u16-local` |
| `func_8002466C` | 35 | 895 | 1344/1344 | `bottom-u16-assignment` |
| `func_8002466C` | 37 | 1090 | 1344/1344 | `top-u16-assignment` |
| `func_8002466C` | 41 | 1425 | 1348/1344 | `top.bottom-u16-assignment` |
| `func_8002466C` | 54 | 2060 | 1348/1344 | `left-v.right-v-u16-assignment` |
| `func_8002466C` | 107 | 5599 | 1388/1344 | `top.bottom.left-v.right-v-u16-assignment` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `top-s32-assignment`, `top-s32-local`, `bottom-s32-assignment`, `bottom-s32-local`, `top.bottom-s32-assignment`, `top.bottom-s32-local` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `left-v.right-v-s32-assignment`, `left-v.right-v-s32-local`, `top.bottom.left-v.right-v-s32-assignment`, `top.bottom.left-v.right-v-s32-local` |
| `func_8002626C` | 7 | 345 | 1340/1344 | `bottom-s16-assignment`, `bottom-s16-local`, `bottom-u16-local` |
| `func_8002626C` | 18 | 990 | 1340/1344 | `top.bottom.left-v.right-v-s16-assignment`, `top.bottom.left-v.right-v-s16-local`, `top.bottom.left-v.right-v-u16-local` |
| `func_8002626C` | 19 | 425 | 1340/1344 | `top-s16-assignment`, `top-s16-local`, `top-u16-local` |
| `func_8002626C` | 19 | 615 | 1340/1344 | `top.bottom-s16-assignment`, `top.bottom-s16-local`, `top.bottom-u16-local` |
| `func_8002626C` | 30 | 730 | 1340/1344 | `left-v.right-v-s16-assignment`, `left-v.right-v-s16-local`, `left-v.right-v-u16-local` |
| `func_8002626C` | 35 | 895 | 1344/1344 | `bottom-u16-assignment` |
| `func_8002626C` | 37 | 1090 | 1344/1344 | `top-u16-assignment` |
| `func_8002626C` | 41 | 1425 | 1348/1344 | `top.bottom-u16-assignment` |
| `func_8002626C` | 54 | 2060 | 1348/1344 | `left-v.right-v-u16-assignment` |
| `func_8002626C` | 107 | 5599 | 1388/1344 | `top.bottom.left-v.right-v-u16-assignment` |

### Early UV stores and interleaved reads

From the narrow-A form, change the order of independent initial stores or slide an initial load past a store that does not consume it.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `load-v1-after-1`, `load-u2-after-1`, `load-u2-after-2`, `load-u3-after-1`, `load-u3-after-2`, `load-u3-after-3` |
| `func_8002466C` | 19 | 250 | 1340/1344 | `load-v0-after-1` |
| `func_8002466C` | 40 | 1050 | 1340/1344 | `stores-0312` |
| `func_8002466C` | 41 | 1045 | 1340/1344 | `stores-3012` |
| `func_8002466C` | 45 | 950 | 1340/1344 | `stores-1203` |
| `func_8002466C` | 45 | 1095 | 1340/1344 | `stores-2013` |
| `func_8002466C` | 45 | 1105 | 1340/1344 | `stores-0213` |
| `func_8002466C` | 45 | 1320 | 1340/1344 | `stores-2130` |
| `func_8002466C` | 45 | 1710 | 1340/1344 | `stores-3102` |
| `func_8002466C` | 46 | 1475 | 1340/1344 | `stores-3210` |
| `func_8002466C` | 46 | 1650 | 1340/1344 | `stores-1023` |
| `func_8002466C` | 47 | 1490 | 1340/1344 | `stores-2310` |
| `func_8002466C` | 48 | 1300 | 1340/1344 | `stores-3201` |
| `func_8002466C` | 48 | 1745 | 1340/1344 | `stores-1302` |
| `func_8002466C` | 49 | 1150 | 1340/1344 | `stores-3021` |
| `func_8002466C` | 49 | 1165 | 1340/1344 | `stores-0231` |
| `func_8002466C` | 49 | 1340 | 1340/1344 | `stores-3120` |
| `func_8002466C` | 49 | 1350 | 1340/1344 | `stores-1230` |
| `func_8002466C` | 50 | 1145 | 1340/1344 | `stores-2103` |
| `func_8002466C` | 50 | 1170 | 1340/1344 | `stores-2031` |
| `func_8002466C` | 50 | 1345 | 1340/1344 | `stores-2301` |
| `func_8002466C` | 50 | 1585 | 1340/1344 | `stores-1032` |
| `func_8002466C` | 50 | 2190 | 1340/1344 | `stores-0132` |
| `func_8002466C` | 51 | 1195 | 1340/1344 | `stores-0321` |
| `func_8002466C` | 52 | 1405 | 1340/1344 | `stores-1320` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `load-v1-after-1`, `load-u2-after-1`, `load-u2-after-2`, `load-u3-after-1`, `load-u3-after-2`, `load-u3-after-3` |
| `func_8002626C` | 19 | 250 | 1340/1344 | `load-v0-after-1` |
| `func_8002626C` | 40 | 1050 | 1340/1344 | `stores-0312` |
| `func_8002626C` | 41 | 1045 | 1340/1344 | `stores-3012` |
| `func_8002626C` | 45 | 950 | 1340/1344 | `stores-1203` |
| `func_8002626C` | 45 | 1095 | 1340/1344 | `stores-2013` |
| `func_8002626C` | 45 | 1105 | 1340/1344 | `stores-0213` |
| `func_8002626C` | 45 | 1320 | 1340/1344 | `stores-2130` |
| `func_8002626C` | 45 | 1710 | 1340/1344 | `stores-3102` |
| `func_8002626C` | 46 | 1475 | 1340/1344 | `stores-3210` |
| `func_8002626C` | 46 | 1650 | 1340/1344 | `stores-1023` |
| `func_8002626C` | 47 | 1490 | 1340/1344 | `stores-2310` |
| `func_8002626C` | 48 | 1300 | 1340/1344 | `stores-3201` |
| `func_8002626C` | 48 | 1745 | 1340/1344 | `stores-1302` |
| `func_8002626C` | 49 | 1150 | 1340/1344 | `stores-3021` |
| `func_8002626C` | 49 | 1165 | 1340/1344 | `stores-0231` |
| `func_8002626C` | 49 | 1340 | 1340/1344 | `stores-3120` |
| `func_8002626C` | 49 | 1350 | 1340/1344 | `stores-1230` |
| `func_8002626C` | 50 | 1145 | 1340/1344 | `stores-2103` |
| `func_8002626C` | 50 | 1170 | 1340/1344 | `stores-2031` |
| `func_8002626C` | 50 | 1345 | 1340/1344 | `stores-2301` |
| `func_8002626C` | 50 | 1585 | 1340/1344 | `stores-1032` |
| `func_8002626C` | 50 | 2190 | 1340/1344 | `stores-0132` |
| `func_8002626C` | 51 | 1195 | 1340/1344 | `stores-0321` |
| `func_8002626C` | 52 | 1405 | 1340/1344 | `stores-1320` |

### Corrected quad and triangle allocation declarations

Uses the complete local-address forms and replaces exact variable names when collapsing the two address assignments.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | `talloc-word-only`, `talloc-word-early-link`, `talloc-local-allocated-address` |
| `func_8002466C` | 33 | 1215 | 1344/1344 | `qalloc-word-only`, `qalloc-word-early-link` |
| `func_8002626C` | 6 | 145 | 1340/1344 | `talloc-word-only`, `talloc-word-early-link`, `talloc-local-allocated-address` |
| `func_8002626C` | 33 | 1215 | 1344/1344 | `qalloc-word-only`, `qalloc-word-early-link` |
| `func_8002466C` | compile error | | | `qalloc-local-allocated-address` |
| `func_8002626C` | compile error | | | `qalloc-local-allocated-address` |

### Voice-loop branch and counter draft

C89 rejected declarations of mode after the guard in the early and dispatch-first forms. Corrected trials follow.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8001AEF0` | 46 | 285 | 1024/1024 | `current-nested-acc-s32`, `current-nested-cached-acc-s32` |
| `func_8001AEF0` | 46 | 480 | 1024/1024 | `current-nested-acc-u32`, `current-nested-cached-acc-u32` |
| `func_8001AEF0` | 63 | 1315 | 1000/1024 | `indexed-nested-acc-s32`, `indexed-nested-cached-acc-s32` |
| `func_8001AEF0` | 64 | 1515 | 1000/1024 | `indexed-nested-acc-u32`, `indexed-nested-cached-acc-u32` |
| `func_8001AEF0` | 65 | 1420 | 1020/1024 | `signed-byte-offset-nested-acc-s32`, `signed-byte-offset-nested-acc-u32`, `signed-byte-offset-nested-cached-acc-s32`, `signed-byte-offset-nested-cached-acc-u32` |
| `func_8001AEF0` | 67 | 1635 | 1028/1024 | `indexed-nested-acc-s16`, `indexed-nested-cached-acc-s16` |
| `func_8001AEF0` | 67 | 1820 | 1028/1024 | `signed-byte-offset-nested-acc-s16`, `signed-byte-offset-nested-cached-acc-s16` |
| `func_8001AEF0` | 67 | 2005 | 1032/1024 | `current-nested-acc-s16`, `current-nested-cached-acc-s16` |
| `func_8001AEF0` | 83 | 583 | 1020/1024 | `member-nested-acc-s32`, `member-nested-cached-acc-s32` |
| `func_8001AEF0` | 83 | 778 | 1020/1024 | `member-nested-acc-u32`, `member-nested-cached-acc-u32` |
| `func_8001AEF0` | 90 | 1098 | 1032/1024 | `member-nested-acc-s16`, `member-nested-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `current-early-acc-s32`, `current-early-acc-u32`, `current-early-acc-s16`, `current-early-cached-acc-s32`, `current-early-cached-acc-u32`, `current-early-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `current-dispatch-first-acc-s32`, `current-dispatch-first-acc-u32`, `current-dispatch-first-acc-s16`, `current-dispatch-first-cached-acc-s32`, `current-dispatch-first-cached-acc-u32`, `current-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `member-early-acc-s32`, `member-early-acc-u32`, `member-early-acc-s16`, `member-early-cached-acc-s32`, `member-early-cached-acc-u32`, `member-early-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `member-dispatch-first-acc-s32`, `member-dispatch-first-acc-u32`, `member-dispatch-first-acc-s16`, `member-dispatch-first-cached-acc-s32`, `member-dispatch-first-cached-acc-u32`, `member-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `indexed-early-acc-s32`, `indexed-early-acc-u32`, `indexed-early-acc-s16`, `indexed-early-cached-acc-s32`, `indexed-early-cached-acc-u32`, `indexed-early-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `indexed-dispatch-first-acc-s32`, `indexed-dispatch-first-acc-u32`, `indexed-dispatch-first-acc-s16`, `indexed-dispatch-first-cached-acc-s32`, `indexed-dispatch-first-cached-acc-u32`, `indexed-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `signed-byte-offset-early-acc-s32`, `signed-byte-offset-early-acc-u32`, `signed-byte-offset-early-acc-s16`, `signed-byte-offset-early-cached-acc-s32`, `signed-byte-offset-early-cached-acc-u32`, `signed-byte-offset-early-cached-acc-s16` |
| `func_8001AEF0` | compile error | | | `signed-byte-offset-dispatch-first-acc-s32`, `signed-byte-offset-dispatch-first-acc-u32`, `signed-byte-offset-dispatch-first-acc-s16`, `signed-byte-offset-dispatch-first-cached-acc-s32`, `signed-byte-offset-dispatch-first-cached-acc-u32`, `signed-byte-offset-dispatch-first-cached-acc-s16` |

### Voice-loop branch and counter forms

Current uses the separate mode symbol. Member and indexed forms read fields through the 8-byte slot type, and the byte-offset form stays within the 32-byte table. Labels give branch shape, access-number reuse and counter type.

| Function | Differing lines | Score | Built/target bytes | Forms |
|---|---:|---:|---|---|
| `func_8001AEF0` | 46 | 285 | 1024/1024 | `current-early-acc-s32`, `current-early-cached-acc-s32`, `current-nested-acc-s32`, `current-nested-cached-acc-s32` |
| `func_8001AEF0` | 46 | 480 | 1024/1024 | `current-early-acc-u32`, `current-early-cached-acc-u32`, `current-nested-acc-u32`, `current-nested-cached-acc-u32` |
| `func_8001AEF0` | 63 | 1315 | 1000/1024 | `indexed-early-acc-s32`, `indexed-early-cached-acc-s32`, `indexed-nested-acc-s32`, `indexed-nested-cached-acc-s32` |
| `func_8001AEF0` | 64 | 1515 | 1000/1024 | `indexed-early-acc-u32`, `indexed-early-cached-acc-u32`, `indexed-nested-acc-u32`, `indexed-nested-cached-acc-u32` |
| `func_8001AEF0` | 65 | 1420 | 1020/1024 | `signed-byte-offset-early-acc-s32`, `signed-byte-offset-early-acc-u32`, `signed-byte-offset-early-cached-acc-s32`, `signed-byte-offset-early-cached-acc-u32`, `signed-byte-offset-nested-acc-s32`, `signed-byte-offset-nested-acc-u32` |
| `func_8001AEF0` | 65 | 1420 | 1020/1024 | `signed-byte-offset-nested-cached-acc-s32`, `signed-byte-offset-nested-cached-acc-u32` |
| `func_8001AEF0` | 67 | 1635 | 1028/1024 | `indexed-early-acc-s16`, `indexed-early-cached-acc-s16`, `indexed-nested-acc-s16`, `indexed-nested-cached-acc-s16` |
| `func_8001AEF0` | 67 | 1820 | 1028/1024 | `signed-byte-offset-early-acc-s16`, `signed-byte-offset-early-cached-acc-s16`, `signed-byte-offset-nested-acc-s16`, `signed-byte-offset-nested-cached-acc-s16` |
| `func_8001AEF0` | 67 | 2005 | 1032/1024 | `current-early-acc-s16`, `current-early-cached-acc-s16`, `current-nested-acc-s16`, `current-nested-cached-acc-s16` |
| `func_8001AEF0` | 77 | 2895 | 1072/1024 | `indexed-dispatch-first-acc-s32`, `indexed-dispatch-first-cached-acc-s32` |
| `func_8001AEF0` | 78 | 3100 | 1072/1024 | `indexed-dispatch-first-acc-u32`, `indexed-dispatch-first-cached-acc-u32` |
| `func_8001AEF0` | 78 | 3235 | 1092/1024 | `signed-byte-offset-dispatch-first-acc-s32`, `signed-byte-offset-dispatch-first-acc-u32`, `signed-byte-offset-dispatch-first-cached-acc-s32`, `signed-byte-offset-dispatch-first-cached-acc-u32` |
| `func_8001AEF0` | 79 | 3490 | 1100/1024 | `signed-byte-offset-dispatch-first-acc-s16`, `signed-byte-offset-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | 81 | 3415 | 1104/1024 | `current-dispatch-first-acc-s16`, `current-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | 83 | 583 | 1020/1024 | `member-early-acc-s32`, `member-early-cached-acc-s32`, `member-nested-acc-s32`, `member-nested-cached-acc-s32` |
| `func_8001AEF0` | 83 | 778 | 1020/1024 | `member-early-acc-u32`, `member-early-cached-acc-u32`, `member-nested-acc-u32`, `member-nested-cached-acc-u32` |
| `func_8001AEF0` | 83 | 2724 | 1092/1024 | `member-dispatch-first-acc-s32`, `member-dispatch-first-cached-acc-s32` |
| `func_8001AEF0` | 83 | 2919 | 1092/1024 | `member-dispatch-first-acc-u32`, `member-dispatch-first-cached-acc-u32` |
| `func_8001AEF0` | 84 | 3530 | 1100/1024 | `indexed-dispatch-first-acc-s16`, `indexed-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | 88 | 3094 | 1104/1024 | `member-dispatch-first-acc-s16`, `member-dispatch-first-cached-acc-s16` |
| `func_8001AEF0` | 90 | 1098 | 1032/1024 | `member-early-acc-s16`, `member-early-cached-acc-s16`, `member-nested-acc-s16`, `member-nested-cached-acc-s16` |
| `func_8001AEF0` | 109 | 3283 | 1084/1024 | `current-dispatch-first-acc-u32`, `current-dispatch-first-cached-acc-u32` |
| `func_8001AEF0` | 110 | 3103 | 1084/1024 | `current-dispatch-first-acc-s32`, `current-dispatch-first-cached-acc-s32` |

### Six-load probes with narrow A-corner locals

Reordered the initial loads with signed halfword u0 and v0 in both grids and the post-tested triangle loop in the second grid. Each digit gives the original load index in the order u0, v0, u1, v1, u2, u3. Each row gives all measured orders for that result.

| Function | Differing lines | Score | Built/target bytes | Orders |
|---|---:|---:|---|---|
| `func_8002466C` | 6 | 145 | 1340/1344 | 012345 012354 012435 013245 021345 102345 012453 012534 013254 013425 014235 021354 021435 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 023145 031245 102354 102435 103245 120345 201345 012543 013452 013524 014253 014325 015234 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 021453 021534 023154 023415 024135 031254 031425 032145 041235 102453 102534 103254 103425 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 104235 120354 120435 123045 130245 201354 201435 203145 210345 301245 013542 014352 014523 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 015243 015324 021543 023451 023514 024153 024315 025134 031452 031524 032154 032415 034125 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 041253 041325 042135 051234 102543 103452 103524 104253 104325 105234 120453 120534 123054 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 123405 124035 130254 130425 132045 140235 201453 201534 203154 203415 204135 210354 210435 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 213045 230145 301254 301425 302145 310245 401235 014532 015342 015423 023541 024351 024513 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 025143 025314 031542 032451 032514 034152 034215 035124 041352 041523 042153 042315 043125 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 051243 051324 052134 103542 104352 104523 105243 105324 120543 123450 123504 124053 124305 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 125034 130452 130524 132054 132405 134025 140253 140325 142035 150234 201543 203451 203514 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 204153 204315 205134 210453 210534 213054 213405 214035 230154 230415 231045 240135 301452 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 301524 302154 302415 304125 310254 310425 312045 320145 401253 401325 402135 410235 501234 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 015432 024531 025341 025413 032541 034251 034512 035142 035214 041532 042351 042513 043152 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 043215 045123 051342 051423 052143 052314 053124 104532 105342 105423 123540 124350 124503 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 125043 125304 130542 132450 132504 134052 134205 135024 140352 140523 142053 142305 143025 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 150243 150324 152034 203541 204351 204513 205143 205314 210543 213450 213504 214053 214305 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 215034 230451 230514 231054 231405 234015 240153 240315 241035 250134 301542 302451 302514 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 304152 304215 305124 310452 310524 312054 312405 314025 320154 320415 321045 340125 401352 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 401523 402153 402315 403125 410253 410325 412035 420135 501243 501324 502134 510234 025431 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 034521 035241 035412 042531 043251 043512 045132 045213 051432 052341 052413 053142 053214 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 054123 105432 124530 125340 125403 132540 134250 134502 135042 135204 140532 142350 142503 |
| `func_8002466C` | 6 | 145 | 1340/1344 | 143052 143205 145023 150342 150423 152043 152304 153024 204531 205341 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 012345 012354 012435 013245 021345 102345 012453 012534 013254 013425 014235 021354 021435 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 023145 031245 102354 102435 103245 120345 201345 012543 013452 013524 014253 014325 015234 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 021453 021534 023154 023415 024135 031254 031425 032145 041235 102453 102534 103254 103425 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 104235 120354 120435 123045 130245 201354 201435 203145 210345 301245 013542 014352 014523 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 015243 015324 021543 023451 023514 024153 024315 025134 031452 031524 032154 032415 034125 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 041253 041325 042135 051234 102543 103452 103524 104253 104325 105234 120453 120534 123054 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 123405 124035 130254 130425 132045 140235 201453 201534 203154 203415 204135 210354 210435 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 213045 230145 301254 301425 302145 310245 401235 014532 015342 015423 023541 024351 024513 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 025143 025314 031542 032451 032514 034152 034215 035124 041352 041523 042153 042315 043125 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 051243 051324 052134 103542 104352 104523 105243 105324 120543 123450 123504 124053 124305 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 125034 130452 130524 132054 132405 134025 140253 140325 142035 150234 201543 203451 203514 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 204153 204315 205134 210453 210534 213054 213405 214035 230154 230415 231045 240135 301452 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 301524 302154 302415 304125 310254 310425 312045 320145 401253 401325 402135 410235 501234 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 015432 024531 025341 025413 032541 034251 034512 035142 035214 041532 042351 042513 043152 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 043215 045123 051342 051423 052143 052314 053124 104532 105342 105423 123540 124350 124503 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 125043 125304 130542 132450 132504 134052 134205 135024 140352 140523 142053 142305 143025 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 150243 150324 152034 203541 204351 204513 205143 205314 210543 213450 213504 214053 214305 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 215034 230451 230514 231054 231405 234015 240153 240315 241035 250134 301542 302451 302514 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 304152 304215 305124 310452 310524 312054 312405 314025 320154 320415 321045 340125 401352 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 401523 402153 402315 403125 410253 410325 412035 420135 501243 501324 502134 510234 025431 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 034521 035241 035412 042531 043251 043512 045132 045213 051432 052341 052413 053142 053214 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 054123 105432 124530 125340 125403 132540 134250 134502 135042 135204 140532 142350 142503 |
| `func_8002626C` | 6 | 145 | 1340/1344 | 143052 143205 145023 150342 150423 152043 152304 153024 204531 205341 205413 |

`func_8002466C` measured 296 of 720 orders. `func_8002626C` measured 297 of 720 orders.

## 2026-11-22 m7-mainretry6 r1

`Effect_scale_step_fade` (1,064 B) remains FUNCTIONAL. The baseline measured 72 changed diff lines, score 3,220, and the original size. The pad-word split gave 166/6,262/1,132. Reordering typed matrix and angle/scale stores reached 178/7,312/1,176 with the fully typed form. A refused cast-access trial reached score 3,085 at 1,056 bytes. Store ordering and address rematerialization remained. No near-match farm run.

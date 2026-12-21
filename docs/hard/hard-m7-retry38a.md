# m7-retry38a r1 — bounded FUNCTIONAL retries

Base `cfc5b5c3f11f056231aca5da611782219308b76e` on swfix. The five deferred retry37b rows ran first, followed by
the remaining `refused-allowed-class-not-bi` census rows from rank 41. Ranks use the original byte size and TSV
order for ties. The 22 measured functions (24,456 target bytes) remain FUNCTIONAL. MATCHING and FAKEMATCH each gained 0 functions and 0 bytes.

The branch screen records files touched by other open lanes. The Coder rules require a section-level conflict
check after a promotion. The trials used scratch copies, and the review range changes only this log.

## Farm searches and linked baselines

The linked stock column gives the PS1 diff score and built/target sizes. Farm scores use the isolated permuter
scorer. The farm column records the seed and its initial score, then the best candidate score. All searches ran
serially on eight cores, with automatic placement. Every collector returned 0 and every final worker reached its
240 s or 300 s time limit (exit 124). `func_800238B4` automatically resubmitted from `muvvbv5f` at 1536 MiB.

| Rank | Function | Linked stock score, bytes | Farm seed and score → best | Farm job, cap, iterations | Disposition |
|---:|---|---|---|---|---|
| 38 | `st17:func_801114E4` | 3249, 676/668 | stock 3295 → 1720 | `msz7cmic`, 300 s, 20,397 | FUNCTIONAL |
| 39 | `st19:func_8010A924` | 3249, 676/668 | ring-pad 3295 → 1905 | `mt6f7ck8`, 300 s, 41,546 | FUNCTIONAL |
| 37 | `st0b:func_801102A4` | 11095, 656/668 | ring-svector-pad 3295 → 2000 | `mtdhpntl`, 300 s, 18,807 | FUNCTIONAL |
| 36 | `st0a:func_80110AC4` | 11095, 656/668 | ring-svector-pad 3295 → 1945 | `mtklexxo`, 300 s, 17,712 | FUNCTIONAL |
| 32 | `main:func_80061E0C` | 3661, 552/540 | ot-reload 3740 → 1970 | `mtrioaz6`, 300 s, 20,909 | FUNCTIONAL |
| 42 | `main:func_8004E490` | 2150, 704/704 | stock 2130 → 450 | `mtychk93`, 240 s, 13,737 | FUNCTIONAL |
| 43 | `main:func_8004EA10` | 2125, 704/704 | stock 2105 → 415 | `mu3w6df8`, 240 s, 33,727 | FUNCTIONAL |
| 45 | `main:func_80040818` | 4169, 760/724 | stock 4540 → 3220 | `mu9j6jjo`, 240 s, 12,188 | FUNCTIONAL |
| 46 | `main:StgFx_spray` | 146, 764/764 | random-reload 90 → 30 | `muf7per5`, 240 s, 6,739 | FUNCTIONAL |
| 47 | `main:func_8004F150` | 5965, 700/764 | stock 9020 → 5235 | `mukouwoo`, 240 s, 8,253 | FUNCTIONAL |
| 53 | `main:func_80051BE4` | 12654, 704/804 | hit-reload 10205 → 7165 | `muqbpe74`, 240 s, 12,023 | FUNCTIONAL |
| 54 | `main:func_800238B4` | 4361, 812/852 | stock 16085 → 14975 | `mv165t6q`, 240 s, 15,380 | FUNCTIONAL |
| 57 | `main:func_8002AEE4` | 3201, 996/996 | stock 32675 → 21370 | `mv6qc6dv`, 240 s, 11,294 | FUNCTIONAL |
| 59 | `main:Debug_draw_text` | 3830, 1048/1104 | stock 3310 → 2735 | `mvcjnlhb`, 240 s, 16,081 | FUNCTIONAL |
| 60 | `main:func_8005C2B8` | 2115, 1132/1128 | stock 13185 → 1985 | `mvi25v89`, 240 s, 10,914 | FUNCTIONAL |
| 62 | `main:func_80022A94` | 17999, 1500/1344 | stock 39100 → 30695 | `mvo8a22f`, 240 s, 9,590 | FUNCTIONAL |
| 64 | `main:func_80018BB8` | 2460, 1620/1624 | display-reload 3310 → 2250 | `mvu0pqkh`, 240 s, 14,013 | FUNCTIONAL |
| 65 | `main:Moji_cmd_E9_number_entry` | 5943, 1832/1828 | stock 5445 → 3140 | `mvzibfcv`, 240 s, 12,753 | FUNCTIONAL |
| 66 | `main:func_8002235C` | 44119, 1532/1848 | frame-pad 51150 → 49155 | `mw56ez1u`, 240 s, 24,007 | FUNCTIONAL |
| 67 | `main:func_80023EA8` | 5231, 1992/1988 | frame-pad 19565 → 18085 | `mwap1hz8`, 240 s, 6,381 | FUNCTIONAL |
| 68 | `main:func_800329D4` | 45212, 2008/1996 | stock 51450 → 44165 | `mwgb7isi`, 240 s, 6,553 | FUNCTIONAL |
| 69 | `main:func_80024F30` | 5073, 2068/2072 | frame-pad 21580 → 19350 | `mwm1m6jp`, 240 s, 14,543 | FUNCTIONAL |

## Measured alternate forms

| Function | Trial | Linked score | Built/target bytes |
|---|---|---:|---|
| `st17:func_801114E4` | stock typed ring with an unused 8 B frame-pad trial | 3103 | 676/668 |
| `st19:func_8010A924` | stock typed ring with an unused 8 B frame-pad trial | 3103 | 676/668 |
| `st0b:func_801102A4` | st17 SVECTOR and signed widths, retaining this overlay's declared halfword table | 3249 | 676/668 |
| `st0b:func_801102A4` | SVECTOR ring with an unused 8 B frame-pad trial | 3103 | 676/668 |
| `st0a:func_80110AC4` | st17 SVECTOR and signed widths, retaining this overlay's declared halfword table | 3249 | 676/668 |
| `st0a:func_80110AC4` | SVECTOR ring with an unused 8 B frame-pad trial | 3103 | 676/668 |
| `main:func_80061E0C` | reload block around last-tag and display-buffer loads | 3601 | 552/540 |
| `main:StgFx_spray` | reload block around random-byte result | 206 | 764/764 |
| `main:func_80051BE4` | reload block around hit-queue head | 12479 | 708/804 |
| `main:func_8002AEE4` | unused 8 B frame-pad trial for measured short prologue | 3465 | 1004/996 |
| `main:func_80022A94` | unused 8 B frame-pad trial for measured short prologue | 18297 | 1504/1344 |
| `main:func_80018BB8` | reload block around display-buffer fetch for draw-mode packet | 3630 | 1620/1624 |
| `main:func_8002235C` | unused 8 B frame-pad trial for measured short prologue | 43921 | 1532/1848 |
| `main:func_80023EA8` | unused 16 B frame-pad trial for measured short prologue | 4901 | 1992/1988 |
| `main:func_80024F30` | unused 8 B frame-pad trial for measured short prologue | 4606 | 2068/2072 |
| `st17:func_801114E4` | independent store order | 2679 | 676/668 |
| `st17:func_801114E4` | reuse delta | 2424 | 676/668 |
| `st17:func_801114E4` | store order reuse delta | 1854 | 676/668 |
| `st19:func_8010A924` | independent store order | 2679 | 676/668 |
| `st19:func_8010A924` | reuse delta | 2424 | 676/668 |
| `st19:func_8010A924` | store order reuse delta | 1854 | 676/668 |
| `st0b:func_801102A4` | independent store order | 2679 | 676/668 |
| `st0b:func_801102A4` | reuse delta | 2424 | 676/668 |
| `st0b:func_801102A4` | store order reuse delta | 1854 | 676/668 |
| `st0a:func_80110AC4` | independent store order | 2679 | 676/668 |
| `st0a:func_80110AC4` | reuse delta | 2424 | 676/668 |
| `st0a:func_80110AC4` | store order reuse delta | 1854 | 676/668 |
| `main:func_80061E0C` | scoped strip link | 3661 | 552/540 |
| `main:func_80061E0C` | offset derived fill | 3966 | 552/540 |
| `main:StgFx_spray` | clamp conditional | 1431 | 780/764 |
| `main:StgFx_spray` | odds top byte | 857 | 772/764 |
| `main:StgFx_spray` | split the z-product shift into 5 and 7 in the original source | 146 | 764/764 |

## Remaining differences

- `st17:func_801114E4` — The best linked ring trial is still 676/668 B. The farm best carries the z value across an independent packet store.
- `st19:func_8010A924` — The target shares the st17 ring code. The pad and packet-order trials still build 676/668 B.
- `st0b:func_801102A4` — The signed SVECTOR and halfword-table form closes part of the packet allocation gap and still builds 676/668 B.
- `st0a:func_80110AC4` — The signed SVECTOR and halfword-table form closes part of the packet allocation gap and still builds 676/668 B.
- `main:func_80061E0C` — The target uses a 0x18 frame against the stock 0x28. The reload trial still builds 552/540 B.
- `main:func_8004E490` — The equal-size clip body still differs. The farm variant takes the scratchpad +0xCC address early and carries an arithmetic result across stores.
- `main:func_8004EA10` — The equal-size clip body still differs. The farm variant takes the scratchpad +0xF4 store address early and reuses a clip-bound local.
- `main:func_80040818` — The stock frame is 0x40 against 0x38, with floor-probe allocation and load ordering differences (retry33b).
- `main:StgFx_spray` — The farm best removes the trial reload boundary and splits one product shift into 5 and 7. Porting that change to the original source gives linked 146. The existing argument allocation still differs.
- `main:func_8004F150` — The clip body is 64 B short in the linked stock build. The allocation and hoisting gap persists (retry33b).
- `main:func_80051BE4` — The hit-head reload adds 4 B and leaves a 96 B size gap, with dispatch and retry register differences (mainrule1).
- `main:func_800238B4` — The stock frame is 0x40 against 0x38. The matrix pointer uses a different GTE input register (retry33b).
- `main:func_8002AEE4` — The linked 8 B pad makes the score worse and adds 8 B of code. The stock frame is 0x10 against 0x18, with GTE and packet scheduling differences (mainrule1).
- `main:Debug_draw_text` — The stock body is 56 B short. The previous GP/absolute-extern settings study still left differences (retry33b).
- `main:func_8005C2B8` — The stock body is 4 B long and the GP-relative scalar versus absolute array difference persists (retry33b).
- `main:func_80022A94` — The 8 B frame pad worsens the linked score. The GTE body is 156 B long in stock.
- `main:func_80018BB8` — The draw-mode buffer reload worsens the linked score. The stock body is 4 B short and the draw loops allocate registers differently (mainrule1).
- `main:Moji_cmd_E9_number_entry` — The stock number-entry frame is 0x90 against 0x80 with a 4 B code-size gap.
- `main:func_8002235C` — The 8 B frame pad improves the linked score and leaves the shared tile-face body 316 B short.
- `main:func_80023EA8` — The 16 B frame pad improves the linked score and leaves a 4 B size gap. The earlier unset-local form remains refused (mainrule1).
- `main:func_800329D4` — The stock frame is 0x20 against 0xC8. The earlier unrolled unpack and dispatch gap remains (mainrule1).
- `main:func_80024F30` — The 8 B frame pad improves the linked score and leaves a 4 B size gap.

## Branch screen and skipped rows

| Source | Open branch hits before search |
|---|---|
| `src/ovl/st17/point_actors_shots.c` | decomp |
| `src/ovl/st19/proximity_actor_shots.c` | decomp |
| `src/ovl/st0b/effects_and_shots.c` | decomp |
| `src/ovl/st0a/shots_and_particles.c` | decomp, lane3 |
| `src/main/game_8005ECE0.c` | decomp |
| `src/main/game_800485E4.c` | decomp, lane3 |
| `src/main/game_8003BE40.c` | decomp |
| `src/main/game_80043F34.c` | decomp |
| `src/main/game_800203A8.c` | decomp, lane3 |
| `src/main/game_80017618.c` | decomp, farmhits |
| `src/main/actor_anim.c` | decomp |

| Rank | Function | Prior retry |
|---:|---|---|
| 41 | `main:func_80033F04` | retry37a |
| 44 | `main:func_80063C30` | retry37a |
| 48 | `st0a:func_80110D60` | retry37b |
| 49 | `st0b:func_80110540` | retry37b |
| 50 | `st17:func_80111780` | retry37b |
| 51 | `st19:func_8010ABC0` | retry37b |
| 52 | `main:func_8003A918` | retry37b |
| 55 | `main:func_80037FB4` | retry37b |
| 56 | `main:Effect_draw_radial_lines` | retry37b |
| 58 | `main:func_8006430C` | retry37b |
| 61 | `st1d:func_80111D78` | retry37b |
| 63 | `main:func_80034EB8` | retry37b |
| 70 | `support:func_801D9C74` | retry37b |

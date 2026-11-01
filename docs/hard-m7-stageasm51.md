# m7-stageasm51: never-ranked lane1 FUNCTIONAL inventory

Merge/range base: `bfeeb3d4a0fcdff79a6f7398ed004feda1415081`. Master merged without conflicts; merge-tree `make check` and `make pc-check` passed before follow-up work.

## Step 0: confirmed pool before code

The starting list has 78 names. After confirming definitions and tiers on the merged tree and checking `tools/dupes.py --list` plus normalized `tools/families.py --json`, 27 FUNCTIONAL functions remain eligible; 51 entries are excluded below. Historical device notes describe the existing or earlier form and do not exclude a fresh device-free attempt under this brief. No function from the closed stageasm44/47/48/50 pool is retried.

Measurements use `tools/diff.py` APIs (`compile_at_g(..., None, nonmatching=True)` and `diff_function`) with the configured compiler, current linked overlay ELF, and expected symbol extent. Each real source unit was compiled once. All scoped units retain -G0. Built and expected bytes come from the object symbol tables. A zero line count alone is not a promotion verdict. Functest presence means a direct qualified production-symbol reference in a fixture.

| Overlay / function | Start lines | Built / expected B | Functest | Earlier lane4 notes |
|---|---:|---:|---|---|
| st14 `func_8010E03C` | 0 | 116 / 116 | no | single-use held pointer D7 (`hard-m7-devsweep2.md:291`) (`docs/hard-m7-stageasm45.md:66`) |
| st14 `func_8010F7BC` | 0 | 204 / 204 | no | single-use held pointer D7 (`hard-m7-devsweep2.md:292`) (`docs/hard-m7-stageasm45.md:68`) |
| st02 `func_80100B6C` | 0 | 292 / 292 | no | store-order device (`hard-m7-devsweep2.md:327`) (`docs/hard-m7-stageasm45.md:15`) |
| st02 `func_80105AB8` | 0 | 368 / 368 | no | isolated unused frame local (`hard-m7-devsweep2.md:108`) (`docs/hard-m7-stageasm45.md:22`) |
| st03 `func_8010D3E4` | 1 | 32 / 28 | yes | shared delay-slot/overlapping entry boundary; C cannot express the entry without a split/ABI decision (`hard-ptrorder.md:731`) (`docs/hard-m7-stageasm45.md:31`) |
| st18 `func_80100AE8` | 2 | 140 / 140 | yes | parked brightness constant D4 (`hard-m7-sweep92.md:61-65; hard-m7-stageasm29.md:19`) (`docs/hard-m7-stageasm46.md:35`) |
| st14 `func_8010C5D4` | 4 | 312 / 312 | no | single-use held pointer D7 (`hard-m7-farmhits23.md:59`) (`docs/hard-m7-stageasm45.md:62`) |
| st14 `func_8010CDB0` | 4 | 1076 / 1076 | yes | eligible; existing independent functest (`docs/hard-m7-stageasm45.md:63`) |
| st15 `func_80101DF8` | 6 | 144 / 136 | yes | parked constant D4 / reordered calls (`hard-m7-devsweep1.md:59; hard-m7-stageasm26.md:9`) (`docs/hard-m7-stageasm46.md:32`) |
| st02 `func_8010469C` | 7 | 468 / 468 | yes | early OT read / store scheduling (`hard-m7-stageasm19.md`, `hard-m7-sw29.md`) (`docs/hard-m7-stageasm45.md:21`) |
| st02 `func_801018DC` | 14 | 256 / 256 | yes | parked constant D4 (`hard-m7-devsweep2.md:38`) (`docs/hard-m7-stageasm45.md:17`) |
| st02 `func_80100694` | 16 | 148 / 148 | yes | parked constant D4 (`hard-m7-devsweep2.md:37`) (`docs/hard-m7-stageasm45.md:14`) |
| st03 `func_8010D400` | 16 | 176 / 192 | yes | shared delay-slot/overlapping entry boundary and held tail address (`hard-ptrorder.md:734`) (`docs/hard-m7-stageasm45.md:32`) |
| st16 `func_80100A7C` | 17 | 168 / 168 | yes | parked mask D4 (`hard-m7-sw29.md:28`) (`docs/hard-m7-stageasm46.md:34`) |
| st07 `func_80100ED0` | 24 | 180 / 188 | yes | parked intermediate (`hard-m7-sweep88.md:14`) (`docs/hard-m7-stageasm46.md:22`) |
| st07 `func_80101810` | 25 | 180 / 188 | yes | parked intermediate (`hard-m7-sweep88.md:14`) (`docs/hard-m7-stageasm46.md:23`) |
| st02 `func_80101CC0` | 28 | 792 / 792 | no | parked constant / isolated frame local (`hard-m7-devsweep2.md:39,682`) (`docs/hard-m7-stageasm45.md:18`) |
| st03 `func_8010AB8C` | 29 | 384 / 368 | yes | single-use pointer held across a call D7 (`hard-m7-devsweep2.md:220`) (`docs/hard-m7-stageasm45.md:28`) |
| st07 `func_801047E0` | 32 | 292 / 292 | yes | parked constant 1 D4 (`hard-m7-stageasm20.md:19`) (`docs/hard-m7-stageasm46.md:24`) |
| st03 `func_8010AA28` | 32 | 352 / 356 | yes | single-use pointer held across a call D7 (`hard-m7-devsweep2.md:219`) (`docs/hard-m7-stageasm45.md:27`) |
| st02 `func_80100F88` | 37 | 328 / 332 | yes | parked mask / store view (`hard-m7-sweep88.md:18`, `hard-m7-sw29.md:20`) (`docs/hard-m7-stageasm45.md:16`) |
| st02 `func_80100524` | 38 | 360 / 360 | yes | fake scalar/overlapping address view (`hard-m7-smallasm2.md:33`, `hard-m7-swarm31.md:9`) (`docs/hard-m7-stageasm45.md:13`) |
| st0f `func_80103A74` | 39 | 452 / 436 | yes | single-use pointer across a call D7 (`hard-m7-devsweep2.md:263`) (`docs/hard-m7-stageasm46.md:26`) |
| st16 `func_801006A8` | 59 | 704 / 712 | yes | early-address and store-order devices (`hard-m7-stageasm20.md:18; hard-m7-sw29.md:23`) (`docs/hard-m7-stageasm46.md:33`) |
| st02 `func_80102ADC` | 65 | 396 / 360 | yes | fake overlapping address view (`hard-m7-smallasm2.md:33`) (`docs/hard-m7-stageasm45.md:19`) |
| st02 `func_8010348C` | 69 | 396 / 360 | yes | fake overlapping address view (`hard-m7-smallasm2.md:34`) (`docs/hard-m7-stageasm45.md:20`) |
| st03 `func_8010AFC0` | 72 | 828 / 780 | yes | isolated unused frame local (`hard-m7-devsweep2.md:110`) (`docs/hard-m7-stageasm45.md:29`) |

## Exclusions from the supplied list

| Overlay / function | Reason |
|---|---|
| st02 `func_80100A28` | not a defined FUNCTIONAL symbol (MATCHING) |
| st03 `func_8010641C` | active-lane exact family: st05:func_801090AC |
| st03 `func_8010885C` | active-lane exact family: st04:func_80102E34, st05:func_8010E0D8, st08:func_8010386C, st0c:func_80103990, st0d:func_801060A4, st10:func_80103010, st11:func_801022CC, st13:func_80109BEC, st1a:func_8010A218 |
| st03 `func_80108EC0` | active-lane exact family: st04:func_80103498, st05:func_8010E73C, st08:func_80103ED0, st0c:func_80103FF4, st0d:func_80106708, st10:func_80103674, st11:func_80102930, st13:func_8010A250, st1a:func_8010A87C |
| st03 `func_8010F060` | active-lane exact family: st08:func_80108D18, st10:func_80109074, st13:func_80110E1C |
| st03 `func_801125F8` | active-lane exact family: st05:func_8012478C, st1a:func_80120950 |
| st03 `func_801134F4` | active-lane exact family: st05:func_8012D61C, st08:Stg_anim_palette_step, st0d:Stg_anim_palette_step, st13:func_80113D98, st1a:Stg_anim_palette_step, st1d:Stg_anim_palette_step, st1e:func_801034B8 |
| st03 `func_80113DB8` | active-lane exact family: st13:func_8011465C |
| st06 `func_801090F0` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8010F024` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8011ED24` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_8011FE3C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st06 `func_80120368` | not a defined FUNCTIONAL symbol (MATCHING) |
| st07 `func_80100D38` | not a defined FUNCTIONAL symbol (MATCHING) |
| st07 `func_80101678` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_80102B50` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_8010A5B0` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0a `func_8010E164` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80106550` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80117938` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0b `func_80117A74` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0e `func_80104058` | not a defined FUNCTIONAL symbol |
| st0e `func_80106288` | not a defined FUNCTIONAL symbol (MATCHING) |
| st0e `func_80108090` | not a defined FUNCTIONAL symbol |
| st0f `func_80101C4C` | active-lane exact family: st04:func_80102E34, st05:func_8010E0D8, st08:func_8010386C, st0c:func_80103990, st0d:func_801060A4, st10:func_80103010, st11:func_801022CC, st13:func_80109BEC, st1a:func_8010A218 |
| st12 `func_801027E0` | active-lane exact family: st04:func_80102E34, st05:func_8010E0D8, st08:func_8010386C, st0c:func_80103990, st0d:func_801060A4, st10:func_80103010, st11:func_801022CC, st13:func_80109BEC, st1a:func_8010A218 |
| st12 `func_80105DA0` | active-lane exact family: st08:func_80108D18, st10:func_80109074, st13:func_80110E1C |
| st14 `func_801023E4` | active-lane exact family: st13:func_80105F14 |
| st14 `func_8010335C` | active-lane exact family: st13:func_80106E8C |
| st14 `func_80103810` | active-lane exact family: st13:func_80107340 |
| st14 `func_80103B10` | active-lane exact family: st13:func_80107640 |
| st14 `func_80104058` | active-lane exact family: st13:func_80108090 |
| st14 `func_80108090` | not a defined FUNCTIONAL symbol |
| st14 `func_801087E0` | active-lane exact family: st09:func_8010A68C, st13:func_8010C0DC, st1a:func_8010D124, st1d:func_80113788 |
| st14 `func_80109040` | active-lane exact family: st09:func_8010AEEC, st13:func_8010C93C, st1d:func_80108670 |
| st14 `func_8010A5F8` | active-lane exact family: st09:func_8010C4A4, st13:func_8010DEF4, st1d:func_80109C28 |
| st14 `func_8010A948` | active-lane exact family: st09:func_8010C7F4, st13:func_8010E244, st1d:func_80109F78, st1d:func_8010EB88 |
| st14 `func_8010AA10` | active-lane exact family: st09:func_8010C8BC, st13:func_8010E30C, st1d:func_8010A040, st1d:func_8010EC50 |
| st14 `func_8010AF40` | active-lane exact family: st09:func_8010CDEC, st13:func_8010E83C, st1d:func_8010A570 |
| st14 `func_8010B39C` | active-lane exact family: st09:func_8010D248, st13:func_8010EC98, st1d:func_8010A9CC, st1d:func_8010F5DC |
| st14 `func_8010B714` | active-lane exact family: st09:func_8010D5C0, st1a:func_8010D7E8 |
| st14 `func_8010B98C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st14 `func_8010BCD8` | active-lane exact family: st09:func_8010DB84, st1a:func_8010DDAC |
| st14 `func_8010C39C` | active-lane exact family: st09:func_8010E248, st1a:func_8010E470 |
| st14 `func_8010C490` | not a defined FUNCTIONAL symbol (MATCHING) |
| st14 `func_801107AC` | active-lane exact family: st05:func_80122764, st09:func_80113878, st13:func_80102C7C |
| st14 `func_801115E0` | active-lane exact family: st05:func_8012478C, st1a:func_80120950 |
| st17 `func_8011338C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st17 `func_8011896C` | not a defined FUNCTIONAL symbol (MATCHING) |
| st1b `func_80107DCC` | active-lane exact family: st08:func_80108D18, st10:func_80109074, st13:func_80110E1C |
| st1c `func_801010C0` | active-lane exact family: st04:func_80102E34, st05:func_8010E0D8, st08:func_8010386C, st0c:func_80103990, st0d:func_801060A4, st10:func_80103010, st11:func_801022CC, st13:func_80109BEC, st1a:func_8010A218 |

## Retry results

Step 0 was committed before production or fixture changes. Results below supersede historical figures for the changed forms.

| Function | Start lines | End lines | Form | C / expected B | What differs |
|---|---:|---:|---|---:|---|
| st14 `Stg_countdown_gate_step` (was `func_8010F7BC`) | 0 | 0 | MATCHING | 204 / 204 | Real typed +4E0 record uses timer +88, count +8A and gate +94; asserted size/offsets. No early single-use pointer. New asm-derived fixture passes 2,977 checks; timer decrement-by-two hand mutant fails 1,051. |

E03C: fresh real-record field form (handler index and signed flag through `StgRec`, late `&pad4F4[0xC]`) measured 4 lines, 116/116 B. Protected farm search j463 / xaecn3ca reached score zero after 104 iterations (3 compile errors, six seconds), but its candidate computes a new byte pointer before the optional call and uses it once afterward, with a redundant parent-pointer assignment. Rejected D7; original FUNCTIONAL body retained at 0 lines, 116/116 B. Callee and entry declarations were immutable (four declarations, manifest SHA-256 `a4f56fe0e01aa3e4ac10abffe31c9e4bdbb3dc39dd7f0cd2d22d4cee7e7617fa`). Fixture passes 962 checks; +500→+504 production hand mutant fails 193 checks.

F7BC's older D7 table rows in devsweep2, farmhits23, functd7 and stageasm45 describe the former raw one-use pointer. They are superseded by the three-field record above. No dedicated hard heading existed to remove.

C5D4 promoted as `Stg_snapshot_anim_step`: real +328 record has distinct flags +4 and random +6 fields with asserted offsets and size. Its random store and later flag reads share that record; no single-use address is held for scheduling. The nonmatching whole-unit probe still reports four relocation/absolute-jump lines, but the plain-C linked `make check` proves all 251 files and the full disc image byte-identical (312/312 B). Thus end distance is zero. Fixture passes 2,306 checks; mask 0x08 to 0x10 mutant fails 576. No dedicated hard heading existed. Earlier D7 rows in farmhits23/stageasm45 describe the superseded raw one-use pointer.

# m7-stageasm42 r1: st1a/st1d FUNCTIONAL retries

Merge/range base: `cce415e400816a2204ed24016fcece425a242324` (master
`a132d297d132d1916e15cd757cf9c261fa10137b`). Merge-tree `make check` and
`make pc-check` passed before follow-up work.

## Step 0: measured inventory before code changes

All 77 guarded functions are FUNCTIONAL; there are no pure ASM functions in these
two overlays. Each measurement uses the same compiler, linked-address resolver,
strict differing-line count and expected symbol extent as `tools/diff.py FUNC
--nonmatching`; compiled once per unit at its unchanged -G0. Counts include
unresolved relocation spellings when NON_MATCHING changes a preceding function's
offset. Sizes are C / original bytes. `tools/dupes.py --list` and
`tools/families.py --json` supplied family membership; the documented spawner
family supplements exact opcode groups.

Recorded device exclusions describe earlier matching forms; this task does not
reintroduce or repair them. In particular, st1d `func_8010D27C` still has its
explicit D7 FUNCTIONAL comment: a raw pointer is held across a call solely for a
saved register. It is excluded here alongside the historical hard-doc exclusions.

13 eligible; 64 excluded.

| Overlay / function | Start lines | C / original B | Form | Eligibility / reason |
|---|---:|---:|---|---|
| st1a `func_801022DC` | 39 | 344 / 348 | FUNCTIONAL | eligible |
| st1a `func_80103CB8` | 21 | 532 / 532 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80103ECC` | 46 | 880 / 876 | FUNCTIONAL | device: hard-dwaudit (empty do/while around stores) |
| st1a `func_8010441C` | 27 | 532 / 532 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80105DD8` | 2 | 152 / 152 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_801066A0` | 36 | 664 / 668 | FUNCTIONAL | device: hard-dwaudit (empty do/while around stores) |
| st1a `func_8010693C` | 2 | 144 / 144 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_80108318` | 14 | 764 / 776 | FUNCTIONAL | active family: st00, st09 |
| st1a `func_8010CBD4` | 0 | 1080 / 1080 | FUNCTIONAL | active family: st00, st09 |
| st1a `func_8010D124` | 0 | 352 / 352 | FUNCTIONAL | active family: st00, st09, st13 |
| st1a `func_8010D7E8` | 24 | 292 / 300 | FUNCTIONAL | active family: st09 |
| st1a `func_8010DDAC` | 1 | 248 / 248 | FUNCTIONAL | active family: st09 |
| st1a `func_8010E470` | 8 | 124 / 128 | FUNCTIONAL | active family: st09 |
| st1a `func_8010E9E4` | 6 | 400 / 400 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_8010EB74` | 4 | 232 / 232 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_8010FB10` | 4 | 384 / 384 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_801146D8` | 0 | 932 / 932 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_80116874` | 21 | 304 / 316 | FUNCTIONAL | active family: st13 |
| st1a `func_80116C10` | 1 | 248 / 248 | FUNCTIONAL | active family: st13 |
| st1a `func_80117658` | 1 | 88 / 88 | FUNCTIONAL | active family: st13 |
| st1a `func_80117B0C` | 2 | 76 / 76 | FUNCTIONAL | device/ABI: hard-m7-swfixst1a (callee cast/extra argument removed) |
| st1a `func_80118270` | 9 | 108 / 108 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80119320` | 0 | 1012 / 1012 | FUNCTIONAL | device: hard-m7-devsweep1 (parked brightness constant) |
| st1a `func_80119714` | 2 | 996 / 996 | FUNCTIONAL | device: hard-m7-devsweep1 (parked brightness constant) |
| st1a `func_8011BA74` | 4 | 528 / 524 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_8011BC80` | 1 | 136 / 136 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8011BDD8` | 112 | 632 / 680 | FUNCTIONAL | eligible |
| st1a `func_8011C080` | 48 | 480 / 480 | FUNCTIONAL | eligible |
| st1a `func_8011C260` | 7 | 868 / 868 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8011CB80` | 45 | 724 / 716 | FUNCTIONAL | eligible |
| st1a `func_80120950` | 76 | 728 / 772 | FUNCTIONAL | active family: st03, st05 |
| st1a `func_80121968` | 51 | 680 / 684 | FUNCTIONAL | eligible |
| st1a `func_80121C14` | 59 | 704 / 704 | FUNCTIONAL | eligible |
| st1a `func_80121ED4` | 22 | 300 / 300 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80122268` | 13 | 480 / 480 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_801226E4` | 91 | 900 / 832 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1a `func_80122A24` | 30 | 420 / 420 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80122DEC` | 43 | 448 / 436 | FUNCTIONAL | eligible |
| st1a `func_80122FA0` | 43 | 448 / 436 | FUNCTIONAL | eligible |
| st1a `func_80124158` | 129 | 1228 / 1216 | FUNCTIONAL | active family: st00, st09, st13 |
| st1a `func_801254E8` | 12 | 228 / 228 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80125628` | 21 | 532 / 536 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80125E80` | 184 | 860 / 932 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_80128F2C` | 183 | 872 / 864 | FUNCTIONAL | eligible |
| st1a `func_801292AC` | 64 | 264 / 248 | FUNCTIONAL | prohibited 248-byte family (task ruling) |
| st1a `func_80129714` | 44 | 204 / 252 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80129BD8` | 35 | 332 / 336 | FUNCTIONAL | eligible |
| st1a `func_80129EC4` | 56 | 500 / 536 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_8012ABE0` | 3 | 296 / 296 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8012AD08` | 1 | 344 / 344 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8012C1C0` | 17 | 104 / 104 | FUNCTIONAL | eligible |
| st1d `func_80100920` | 117 | 1436 / 1304 | FUNCTIONAL | device: hard-m7-swarm31 (unused frame locals) |
| st1d `func_80101DFC` | 14 | 248 / 268 | FUNCTIONAL | device: hard-m7-stageasm7 (single-use held pointer) |
| st1d `func_8010253C` | 13 | 228 / 216 | FUNCTIONAL | device: hard-m7-devsweep2 (single-use held raw pointer, D7) |
| st1d `func_80102864` | 13 | 400 / 400 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_80102B54` | 47 | 512 / 520 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_80106560` | 14 | 764 / 776 | FUNCTIONAL | active family: st00, st09 |
| st1d `func_80108670` | 10 | 408 / 408 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010965C` | 6 | 268 / 268 | FUNCTIONAL | active family: st09 |
| st1d `func_80109C28` | 16 | 340 / 340 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_80109F78` | 15 | 200 / 200 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010A040` | 12 | 236 / 236 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010A9CC` | 0 | 180 / 180 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010B77C` | 44 | 288 / 340 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_8010CF78` | 18 | 268 / 268 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_8010D27C` | 9 | 424 / 424 | FUNCTIONAL | device: existing FUNCTIONAL D7 comment, text_8010A570.c; recorded below |
| st1d `func_8010E278` | 6 | 268 / 268 | FUNCTIONAL | active family: st09 |
| st1d `func_8010E384` | 14 | 268 / 272 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010EB88` | 15 | 200 / 200 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010EC50` | 12 | 236 / 236 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010F5DC` | 0 | 180 / 180 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_801109A4` | 129 | 1228 / 1216 | FUNCTIONAL | active family: st00, st09, st13 |
| st1d `func_801113A4` | 182 | 860 / 936 | FUNCTIONAL | active family: st13 spawner (hard-m7-sweep72; non-identical symbols) |
| st1d `func_80111AF0` | 3 | 184 / 184 | FUNCTIONAL | eligible |
| st1d `func_80111D78` | 174 | 1196 / 1248 | FUNCTIONAL | eligible |
| st1d `Stg_anim_palette_step` | 11 | 500 / 500 | FUNCTIONAL | active family: st00, st03, st05, st08, st0d, st13, st17 |
| st1d `func_80113788` | 21 | 344 / 352 | FUNCTIONAL | active family: st00, st09, st13 |

## Retry figures

| Function | Start | End | Form | Built / expected B | Remainder / evidence |
|---|---:|---:|---|---:|---|
| st1d `Stg_tile_restore_tick` (`func_80111AF0`) | 3 | 0 | MATCHING | 184 / 184 | Existing `IdxRecord` array row selects its `node` field. This removes the differing `addu` operand order without a scalar alias or early pointer. Fresh linked diff MATCH; quick suite PASS 66,291,913 checks; retained test PASS 413 checks. Production hand mutant `node = f2C` killed 127/413 checks. Required 30-minute farm permuter j409 / wcp3jne0 is still running; result will be recorded before the final report. |

## Eligible ranking

- st1d `func_80111AF0`: 3 lines, 184 / 184 B.
- st1a `func_8012C1C0`: 17 lines, 104 / 104 B.
- st1a `func_80129BD8`: 35 lines, 332 / 336 B.
- st1a `func_801022DC`: 39 lines, 344 / 348 B.
- st1a `func_80122DEC`: 43 lines, 448 / 436 B.
- st1a `func_80122FA0`: 43 lines, 448 / 436 B.
- st1a `func_8011CB80`: 45 lines, 724 / 716 B.
- st1a `func_8011C080`: 48 lines, 480 / 480 B.
- st1a `func_80121968`: 51 lines, 680 / 684 B.
- st1a `func_80121C14`: 59 lines, 704 / 704 B.
- st1a `func_8011BDD8`: 112 lines, 632 / 680 B.
- st1d `func_80111D78`: 174 lines, 1196 / 1248 B.
- st1a `func_80128F2C`: 183 lines, 872 / 864 B.

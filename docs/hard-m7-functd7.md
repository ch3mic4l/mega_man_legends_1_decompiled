# m7-functd7: overlay FUNCTIONALs retried under the D7 ruling (2026-10-27)

Ruling: a named typed sub-record pointer reaching 2+ distinct fields is MATCHING; a one-field or one-use pointer stays the device.
Result of r1: 2 MATCHING (`func_801028BC` st0e, `func_8010B084` st09, via `StgBytes64`), the rest below stay FUNCTIONAL.

| Function(s) | Unit | Figure | Why it stays |
|---|---|---|---|
| `func_8010A9CC` (st1d), `func_8010B39C`, `func_8010EC98`, `func_8010F5DC` (st09), `func_80104A80` (st0e), `func_8010D248` (st09) | blk64 family | typed `bytes64` view plus inlined single-use `blk348`/`sub[0x3F]` pointer: 168 vs 180 B, 8 differing lines (`func_80104A80`: 156 vs 180 B, permuter score 669) | the second pointer is a one-use device; `StgBytes64` alone does not remove it |
| `func_8010405C` (st13), `func_80106898`, `func_8011661C` | st13, others | pointer inlined: 2 differing lines each; permuter 30 min, no score 0 | one field (+0xD6) through one use: still the device (2026-10-27 ruling) |
| st09 `func_8010BED8` group (6) | st09 | inlined: 264 vs 268 B, 4 differing lines | single-use pointer |
| `func_80106278` | st0e | inlined: 716 vs 728 B | single-use pointer |
| `func_80116A2C` | | overlapping stores plus a `PS1_ORDER` barrier | store-order device, not a pointer shape |
| `func_80106254` | | early-read device | not a pointer shape |
| `func_8010A9EC` | | permuter already run (score 280) | register-allocation figure |
| about 30 others | various | m7-d7conv1 "single use, stays FUNCTIONAL", D10 store order, D5/D8, rodata-link | rows in `docs/hard-m7-devsweep2.md` / `docs/hard-m7-farmhits23.md` stand |

Hit rate: 2 of about 40 tries; stopped early (brief: stop when the rate is near zero).

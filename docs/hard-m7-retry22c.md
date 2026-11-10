# m7-retry22c: stage FUNCTIONAL retries in st0b to st15, smallest first (lane4)

Lane 4, task m7-retry22c r1, base `1128839957`. Figures are `tools/diff.py --nonmatching` differing lines against the target.

Gained 8 MATCHING: st0d `func_8010964C`, `func_80109834`, `func_80107EF8`, `Stg_near_actor_init`, `func_801029D4`; st14
`func_8010E800`; st0e `func_80102104`; st13 `Stg_near_actor_init`. All but `func_801029D4` were held only by the +0x15C cast
word store (solsw127/solsw134 measured 1 line, `sh` against `sw`, before the 2026-11-07 macro): `STG_SET_SCALEZ_COLOUR` closes
it. `func_801029D4` uses the 2026-11-08 ruling (a typed pointer passed unchanged to two calls).

## Misses (need shared StgRec types; `include/ovl/stgrec.h` was off limits for this task)

| Unit | Function | Size | Figures | Why it stays |
|---|---|---|---|---|
| st0d/text_80104C9C | `func_80109944` | 244 B | current form MATCH (device form) | The +0x15C, +0x44/0x48 (StgMove `ang`), +0x54/0x58 (`rot`, `STG_SET_HALF_PAIR`), +0x64 and +0x350 stores have honest forms, but two do not: the word clear at +0x74 covers `u8 f74` plus `pad75[3]`, and the byte store at +0x360 hits `s16 f360`. Needs StgRec work (a word at 0x74, a byte view at 0x360). Not rebuilt in a partial form. |
| st0e/text_8010148C | `Stg_actor_variant_init` | 408 B | current form MATCH (device form, D7) | Inspected only: byte stores at +0x67, +0x73, +0x384, +0x386 and a word at +0x74 with no StgRec field, the halfword at +0xC8 cast, and the `block` pointer (+0x348) used once after a call (D7). Needs the same StgRec fields as `func_80109944`. |
| st13/text_80104F90 | `Stg_actor_variant_init` | 408 B | as the st0e copy | Same code as the st0e copy. |
| st0c/text_80105868 | `func_80107C1C` | 316 B | 24 lines (stagerule1 F360) | Inspected only: byte stores into the halfword fields `f36A` (both bytes), `f36C` and `f370`. Needs those fields split into bytes in StgRec; family st10 `func_80107940`, st11 `func_80106558`. |

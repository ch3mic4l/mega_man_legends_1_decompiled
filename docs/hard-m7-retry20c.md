# m7-retry20c r1: match retry, stage FUNCTIONALs (lane1)

Eight of the pool's 23 functions went MATCHING (two more, st1d `func_80111C1C` and shl_09 `Shl09_spawn_forward_effect`, went back to FUNCTIONAL in r2): each held the carry temp refused 2026-11-02, and the plain assignment placed
ahead of the independent stores needs no temporary (store order ruling 2026-11-01). The functions below stay FUNCTIONAL.

| Function | Figures (lines, score, built/expected B) | Form tried this round | Why it stays |
| --- | --- | --- | --- |
| st00 `func_8010A844` | 7 lines, 35, 388/388: all seven are relocation display, the code is identical | `STG_SET_SCALEZ_COLOUR(obj, 0x200, 0)` for the +0x15C cast store (same figures); `tbl` inline 13/270; `kind` inline 9/95; both inline 13/270; six orders of the seven stores with both inline 13/270 to 22/760; typed `obj->f158` store 12/310 | Identical only with `tbl` and `kind` read above independent stores and no call between (refused 2026-11-04), and with +0x158 stored through a byte offset. The macro alone clears the +0x15C device |
| st07 `Stg_entry_setup` | 9, 480, 348/348 | the other orders of the three word stores: 9/480 (two orders), 14/650 (three orders) | Only the F354 early pointer matches (refused 2026-11-03) |
| shl_05 `func_800D935C` | 38, 1605, 220/244 | none new | The original stores the position halfwords back to themselves, which only `x = x` reproduces (D2, always a device). Family of 9, same asm |
| st16 `func_80100A7C` | 14, 110 | none new | Player address held across a call for one use (D7, 2026-11-03) |
| st16 `Stg_entry_setup` | 0 | none new | Identical only with the F354 early pointer (refused 2026-11-03) |
| st0e `func_8010B6D0` | 0 | none new | Identical only with the early f2C pointer used once after calls (D7) |
| st0e `Stg_obj_init_child` | 0 | none new | Same early f2C pointer (D7); routing the first f2C store through it is the same field twice, still D7 (2026-11-02). Direct stores: 12 lines, 296/308 (retry14a) |
| st00 `func_80107060` | 21, 693, 344/352 | none new | Early single-use +0x308 pointer (D7), no second distinct field |
| shl_0d `func_800D8988` | 19, 684, 212/228 | none new | Typed pointer reading one field twice (D7, 2026-11-02) |
| shl_0a `func_800D8A88` | 0 | none new | Identical only with identical arms (D12) and unused frame locals whose sibling is in another overlay (refused 2026-11-04). Device-free forms: 32 lines, 348/352 (solsw132) |
| shl_04 `func_800D8AE4` | 37, 793 | none new | Frame gap whose sibling is in another overlay (refused 2026-11-04) |
| st08 `func_8010F6C4` | 22, 340 | not retried | Register allocation and two load orders; three earlier farm searches and families12 (hard-m7-stageasmfam1.md) |
| shl_06 `func_800D8854` | 50, 2836, 544/536 | not retried | Far from a match, no new form to try in the time box |
| st1d `func_80111C1C` | 24, 1225, 308/304 with the typed row; 0 with the byte-offset casts | r2: `extern Row D_80115258[]`, a 10-byte `PS1_LAYOUT` row of four `u16`, a `u8` and pad, fitting the 0x3C table (6 rows): `s32 row` after the two constant stores, no local at all, `s8 row`, `u16 h[4]` in the row, swapped constant stores: all 24 lines, 308/304. Initializer at the declaration 27 lines, 300/304; `(D_80115258 + row)->f0` 27 lines, 276/304 | Only the byte-offset cast reads of `extern u8 []` tables match (refused 2026-11-03, restated 2026-11-08). With the row the scheduler puts the two constant stores after the first loads. The temp-free body stays |
| shl_09 `Shl09_spawn_forward_effect` | 0 | none new | Identical only with a local word/halfword union for the 16.16 sums and the one-use `hw`. No ruling covers it (the +0x15C union, refused 2026-11-04, is the nearest); put to the user in the r2 report. The temp-free body stays |

## Family copies not ported

Same asm as a function that went MATCHING, in files another lane's branch changes, so left alone:

- st00 `func_801075D0`: st09 `func_8010ABFC`, st13 `func_8010C64C`, st14 `func_80108D50`, st1a `func_8010D694`, st0e `func_80101F4C`, st1d `func_80113CF8` (`decomp`).
- st08 `func_8010E6C4`: st04 `func_8010967C`, st05 `func_8012916C`, st0d `func_8010A670`, st10 `func_8010D2AC`, st19 `func_8010DDB4` (`swfix`).

Each of these copies carries the same carry temp, so the same edit should apply once its file is free. `git grep` finds 65 carry-temp
comments in 39 files still; none outside this pool was measured.

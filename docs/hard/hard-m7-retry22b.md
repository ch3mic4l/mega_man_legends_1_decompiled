# m7-retry22b r1: stage FUNCTIONAL retries, st00 to st0a (decomp lane)

Lane decomp (mml-coder2), base `a3499029c`, no master merge, 2026-11-09. Pool: the `#ifdef NON_MATCHING` functions of st00..st0a,
sized from the asm, smallest first, skipping every file changed on `farmhits lane3 lane4 swfix lane6` or on this branch since master.
The 11-07 / 11-08 macros (`STG_SET_SCALEZ_COLOUR`, `STG_SET_HALF_PAIR`, `STG_SET_BYTE_PAIR`) were the main new tool: the st05
`paprika_and_talkers` / `vertical_scene_actors` functions were skipped by m7-scalez2e only because farmhits changed those files then.
Figures: `tools/diff.py FUNC --nonmatching --unit stXX/UNIT`.

## MATCHING (5)

| Function | Unit | Form |
|---|---|---|
| st05 `func_80117130` | paprika_and_talkers | `STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0)` then `f15E = 0x4210`; nothing else |
| st05 `func_801179D4` | paprika_and_talkers | `STG_SET_SCALEZ_COLOUR(obj, 0x200, 0)`; the read of the word before `D_80131894` keeps the `PS1_P` form of its MATCHING sibling `func_80117CFC`; r2: the `func_80048E6C` result goes into `ground_y`, `f158` is stored before `pos.y` as in the asm (review P2), still MATCH |
| st05 `func_8011049C` | vertical_scene_actors | macro; pos.y read as `(u16)` (lhu, NEEDED: 1 line), `StgCnt` f04 / f00 for the counter record, the call kept ahead of the read |
| st06 `func_80111EE4` | path_movers_and_talkers | `STG_SET_HALF_PAIR` over sub.f4/f6, f44/f46, f48/f4A; `STG_SET_BYTE_PAIR` over state/f0B; `D_8012BA50` typed `StgPos32` (its only user), `rec->f354 = rec->pos` |
| st06 `func_8010F35C` | timed_motion_actors | pair macros over f64/f66, f330/f332, f334/f336, f354.x/y, state/f0B; `&rec->f03`; the f0C copy carried across the f78 store is gone (read into a local after the stores); f6E read once into an `s16` local after the f78 store (rereading: 13 lines, 316 vs 308 B) |

## Stays FUNCTIONAL (7)

| Function | Unit | Size | Why |
|---|---|---|---|
| st05 `func_80117380` | paprika_and_talkers | 272 | pos is copied to +0x374 with `swl/swr` (a `StgPos` at 0x374, StgRec has u16 f374..f37A) and +0x36C is a word over f36C and `pad36E`: both need `include/ovl/stgrec.h` fields (off limits) |
| st05 `func_80110C64` | vertical_scene_actors | 212 | the word clear at +0x348 covers `sub.flags` (u16) and the bytes `f2`/`cnt`: the refused `STG_CLEAR_WORD` case. Same store in its copies st03 `func_8010BA38`, st08 `func_8010683C`, st0a `func_80107700`, st06 `func_8010C5C4` (not tried for that reason) |
| st03 `func_8010B6D0` | forest_dialog_partner | 268 | the word at +0x74 covers `f74` (u8) and `pad75`: `STG_CLEAR_WORD` again (pairstudy1 counted it A1 with that macro) |
| st05 `func_80111CEC` | talk_npcs | 368 | word stores over four-byte groups of the companion (child +0x8 over f08/f09/state/f0B, +0xC), a `St05P8` copy at +0x54 and the +0x328 view; no macro covers them |
| st06 `func_80117160` | scene_flyer | 304 | word and halfword casts at +0x444..+0x4CC, where StgRec has no fields (struct work in stgrec.h) |
| st0a `func_80104030` | near_actors | 292 | the pointer word at +0x368 over the u16 pair f368/f36A (no macro; unions refused) and pos copied to +0x35C as two aligned `lw`/`sw` (a 4-aligned position type) |
| st09 `func_80107D28` | kind_actors | 300 | question below: with the pair macros and a file-local tail view at +0x348 (flags, f4..fA, f14..f1A, f34/f36/f38: 9 field uses) it MATCHES only while it copies the record's 16.16 position into a stack local it never reads; without that copy 36 lines, 268 vs 300 B. Measured and reverted |

Not tried: st0a `func_80112638` (the `func_800D935C` self-store family belongs to m7-selfstore1/2).

## r2 (review P2)

- st05 `func_801179D4`: the call result is held in `ground_y`, then `f158 = 0x02000200`, then `pos.y = ground_y`: the original's
  order (`sw f158` at 0x80117A20, `sh pos.y` at 0x80117A28). MATCH, stays MATCHING; formlint clean, devicelint (0c3a70ea5) 0 findings.
- st05 `func_80117130` (sibling, same commit): its C already follows the asm's store order (f158/f15C/f15E/f78 before the call,
  then `pos.y`, then `f20`); no change.

## Found work

- `include/ovl/stgrec.h`: a `StgPos` field at 0x374 and a field for 0x36E would let st05 `func_80117380` drop its last casts.
- `D_80131894`: the asm reads `tbl + f0D * 8 - 4`, a table of word pairs starting at 0x80131890; typing it would replace the `PS1_P`
  read in `func_801179D4` and `func_80117CFC` (symbol work in st05).
- `FTG_ST06_201C` (`src/pc/functest/wraps.h` / `wraps.c`, the `func_8011201C` wrap) is unused now that `st06_func_80111EE4.c` is gone;
  left in place (shared files, smallest change), a cleanup can drop it.

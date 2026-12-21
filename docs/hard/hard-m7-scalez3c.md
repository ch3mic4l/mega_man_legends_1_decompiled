# m7-scalez3c: the +0x15C scale/colour stores, st06 unowned FUNCTIONALs

Task m7-scalez3c r1 (lane1, branch `farmhits`, BASE d9441275907735be5f36f445e632c413f9029f3f). It rewrites the `*(u32 *)` cast
store at +0x15C (z in the low half, colour in the high half) of the st06 pool flagged by the hard-doc triage (tables (b) of
`m7-hardtriage1a` and `m7-hardtriage1b`) to `STG_SET_SCALEZ_COLOUR(rec, z, colour)` (`include/ovl/stgrec.h`, ruling 2026-11-07,
lane rules LR203-206). A function that matches with no other hand-written cast goes MATCHING (its functest stays). A function that
misses, or still holds another cast or byte-offset store or read over typed fields, gets one honest attempt and otherwise stays
FUNCTIONAL with the macro in its C. The st06 macro work in `timed_motion_actors.c` and `scene_flyer.c` (earlier tasks) is untouched.

## Result: 29 functions, 19 MATCHING, 10 FUNCTIONAL, 0 skipped (r2 promoted `func_801157A0`)

No other lane branch (decomp, lane3, lane4, swfix, lane6) changed a pool file when each file was started, so nothing was skipped.

| file | MATCHING | FUNCTIONAL with the macro (why) |
|---|---|---|
| `talk_npc_13.c` | `func_801134B8`, `func_80113784`, `func_80113A1C` | `func_80113DE4` (2 other casts + a frame gap) |
| `leashed_scene_actors.c` | `func_801144DC`, `func_801157A0`, `func_80115524`, `func_8011594C`, `func_80115FA8`, `func_80116D28` | `func_80115BAC` (StgPos view at +0x364; the field form misses by 18 lines), `func_80115128` (word clears over f08..f0F; the byte-field form misses by 10 lines, 200 vs 176 B), `func_80114988` (frame gap) |
| `text_80113EA0.c` | | `func_801141EC` (frame gap + 2 casts; functest is its twin `st06_func_80113DE4`) |
| `contribution_talkers.c` | `func_8010D7E8`, `func_8010DAE0`, `func_8010DD70`, `func_8010E234` | |
| `path_movers_and_talkers.c` | `func_801129A4`, `func_80112C9C`, `func_80112F34` | `func_80111EE4` (word clears over `sub.f4`, f44/f46, f48/f4A and a halfword over state/f0B; the field form misses by 12 lines, 328 vs 312 B) |
| `charge_and_path_actors.c` | | `func_80110CFC` (F354 early pointer + 4 casts) |
| `near_actors.c` | `func_8010BE64`, `func_8010C0F4`, `func_8010C408` | `func_8010C5C4` (word stores over sub/f350/f352/f354; the honest field form misses by 14 lines), `Stg_near_actor_init` (StgSub348 view; the honest form misses by 37 lines), `func_80108394` (9 other casts) |

The weak-pool union views (`8010DD70`, `8010E234`, `80112C9C`, `80112F34`) were the +0x15C word itself: with the macro they need no
other cast and match.

## Notes

- **Plain forms after promotion.** formlint's plain matches were all applied and every function still MATCHes: plain casts in
  8010C0F4, 8010DAE0, 8010DD70, 8010E234, 80112C9C, 80112F34, 80113784; local widths in 801134B8 (`py` s32) and 801144DC
  (`new_y` u32, two `(u8)` casts dropped).
- **Rereads.** In the StgMove init family (8010C0F4, 8010DAE0, 8010DD70, 8010E234, 80112C9C, 80112F34, 801134B8, 80113784)
  `pos.x`/`pos.y`/`pos.z` are read again for pos2 rather than cached; each NEEDED site carries its figure comment (a cached
  local changes 60 / 38 and 35 differing lines and shrinks the function by 4 bytes; 8010DAE0 59 / 37).
- **Store-order comments dropped.** Comments that kept a store order "for the match" (8010C0F4, 8011594C) were removed: store
  order is never a device (ruling 2026-11-01), so the code stands without them. A stale FUNCTIONAL header in `near_actors.c`
  was deleted with them.
- **Cast grep of the promoted bodies.** `\*\((u|s)(8|16|32) \*\)` and `+ 0x` inside a cast: 0 hits in all 18. The pointer
  casts left are calls to `u8 *` library prototypes (`func_8002F9C4`, `func_800322A8`, ...), the `StgMove *` view of the record
  (`m = (StgMove *)rec`), and in `func_80116D28` the `(StgTabRec *)tab_bytes` view of its third parameter, whose `u8 *` type is
  fixed by the dispatcher type `StgFnScene(StgRec *, u8 *, u8 *)` (the sibling handler `func_80116DD4` takes `u8 *` too).
- **Macro and f15E.** Several bodies store `f15E = 0x4210` right after `STG_SET_SCALEZ_COLOUR(rec, z, 0)`: the asm has both
  stores (the word with colour 0, then the halfword), so both stay.

## r2 attempts (review m7-scalez3c r1, P3)

One attempt each, with `tools/diff.py FUNC --nonmatching`:

| function | form tried | result |
|---|---|---|
| `func_801157A0` | `pos2 = pos`, `fix2 = fix`, `rot2 = rot` through `(StgMove *)r` | MATCH with the view cast on each copy, promoted. A function-scope `StgMove *m` takes a second saved register (33 lines, 288 vs 280 B); a bare block around `m` also matches but exists only for the allocation, so it was not used. |
| `func_80115BAC` | `f364..f36A` set field by field from `pos`, `sub.f4` for the +0x34C store | 18 lines. The asm copies the 8 bytes as one unaligned pair (lwl/lwr, swl/swr), which needs an `StgPos` at +0x364 over four separate halfword fields. |
| `func_80115128` | byte stores to f08..f0B and f0C..f0F, `(u8)r->f0C` | 10 lines, 200 vs 176 B. The asm has two word clears; a hand-written cast store and `STG_CLEAR_WORD` are refused (11-04, 11-08). |
| `func_80111EE4` | halfword stores to `sub.f4/f6`, f44..f4A, byte stores to state/f0B, `r->f354 = r->pos` | 12 lines, 328 vs 312 B. Same word clears. |

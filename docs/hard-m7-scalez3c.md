# m7-scalez3c: the +0x15C scale/colour stores, st06 unowned FUNCTIONALs

Task m7-scalez3c r1 (lane1, branch `farmhits`, BASE d9441275907735be5f36f445e632c413f9029f3f). It rewrites the `*(u32 *)` cast
store at +0x15C (z in the low half, colour in the high half) of the st06 pool flagged by the hard-doc triage (tables (b) of
`m7-hardtriage1a` and `m7-hardtriage1b`) to `STG_SET_SCALEZ_COLOUR(rec, z, colour)` (`include/ovl/stgrec.h`, ruling 2026-11-07,
lane rules LR203-206). A function that matches with no other hand-written cast goes MATCHING (its functest stays). A function that
misses, or still holds another cast or byte-offset store or read over typed fields, gets one honest attempt and otherwise stays
FUNCTIONAL with the macro in its C. The st06 macro work in `text_8010EE38.c` and `text_80116DD4.c` (earlier tasks) is untouched.

## Result: 29 functions, 18 MATCHING, 11 FUNCTIONAL, 0 skipped

No other lane branch (decomp, lane3, lane4, swfix, lane6) changed a pool file when each file was started, so nothing was skipped.

| file | MATCHING | FUNCTIONAL with the macro (why) |
|---|---|---|
| `text_8011335C.c` | `func_801134B8`, `func_80113784`, `func_80113A1C` | `func_80113DE4` (2 other casts + a frame gap) |
| `text_801142A8.c` | `func_801144DC`, `func_80115524`, `func_8011594C`, `func_80115FA8`, `func_80116D28` | `func_80115BAC` (StgPos and s16 casts at +0x364/+0x34C), `func_801157A0` (PS1-layout Bytes8/Quad4 copies), `func_80115128` (other casts), `func_80114988` (frame gap) |
| `text_80113EA0.c` | | `func_801141EC` (frame gap + 2 casts; functest is its twin `st06_func_80113DE4`) |
| `text_8010D2E8.c` | `func_8010D7E8`, `func_8010DAE0`, `func_8010DD70`, `func_8010E234` | |
| `text_8011146C.c` | `func_801129A4`, `func_80112C9C`, `func_80112F34` | `func_80111EE4` (word read of `sub.f4`, views at +0x354, words at +0x44/+0x48) |
| `text_8010FF90.c` | | `func_80110CFC` (F354 early pointer + 4 casts) |
| `text_80107B94.c` | `func_8010BE64`, `func_8010C0F4`, `func_8010C408` | `func_8010C5C4` (word stores over sub/f350/f352/f354; the honest field form misses by 14 lines), `Stg_near_actor_init` (StgSub348 view; the honest form misses by 37 lines), `func_80108394` (9 other casts) |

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
  order is never a device (ruling 2026-11-01), so the code stands without them. A stale FUNCTIONAL header in `text_80107B94.c`
  was deleted with them.
- **Cast grep of the promoted bodies.** `\*\((u|s)(8|16|32) \*\)` and `+ 0x` inside a cast: 0 hits in all 18. The pointer
  casts left are calls to `u8 *` library prototypes (`func_8002F9C4`, `func_800322A8`, ...), the `StgMove *` view of the record
  (`m = (StgMove *)rec`), and in `func_80116D28` the `(StgTabRec *)tab_bytes` view of its third parameter, whose `u8 *` type is
  fixed by the dispatcher type `StgFnScene(StgRec *, u8 *, u8 *)` (the sibling handler `func_80116DD4` takes `u8 *` too).
- **Macro and f15E.** Several bodies store `f15E = 0x4210` right after `STG_SET_SCALEZ_COLOUR(rec, z, 0)`: the asm has both
  stores (the word with colour 0, then the halfword), so both stay.

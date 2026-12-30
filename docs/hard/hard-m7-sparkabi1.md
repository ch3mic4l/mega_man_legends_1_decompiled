# Spark endpoints passed by value

F194 (st0e), F208 (st14) and F232 (st1a) share the same 864-byte update target. Reducing endpoint alignment to two bytes recovered all eight halfword loads in F194. It also added initialization stores and broke the matching line helper. All three updates stay FUNCTIONAL with their original MATCHING helpers.

## What changed in the trial

Experiment 5 in `docs/hard/tail-census.md` (lane7 at `657fa3325e`) requires two things in the same link. The caller must reload eight unsigned halfwords without extra stores. The callee must retain its 248-byte match. The [earlier constructions](hard-m7-astrapass10.md#fix-round-2) kept the word-aligned parameter and reloaded four words even after separate halfword copies. The [reverted route](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) split the callee and left pads unwritten. The by-address exception in [P10](../lane-rules-promotion.md#ps1-exact) does not cover a by-value argument.

Both builds used the real `st0e/switches_and_objects` translation unit in a disposable checkout. Only the `Stg_fx_sparks_update` guard selected its C body. Each build linked `build/us/ovl/st0e.elf` with the normal Ninja rules. `tools/diff.py` resolved relocations against that fresh link for both functions. The compiler was the configured PSX cc1 2.7.2 at `-O2 -G0 -funsigned-char` with the overlay flags. Separate `-dr -dg` dumps used the same preprocessed source and a compile-time size and alignment assertion. Neither dump flags nor assertions entered the linked comparison.

* **Word control.** Keep the existing `u32 xy`, `s16 z`, `s16 pad` structure. The caller packs the projected coordinates and initializes both pads to zero. The callee copies each `xy` member into the line slot.
* **Halfword trial.** Keep the by-value prototype and definition in agreement. Use `typedef struct { s16 x, y, z, pad; } StgSparkPt;` and declare `StgSparkPt p0 = {0}, p1 = {0};` before projection. Write x, z and y directly into each object in the original order and call `Stg_fx_spark_line(p0, p1, brightness);`. At the two slot stores, use `(u16)start.x | ((u32)(u16)start.y << 16)` for `xy0` and the same expression with `end` for `xy1`. Leave the colour and depth calculations alone.

## Measurements

MJS `261216-214021-4552c7` at `bd00269ccb274d0ca552698ca0d82a19b52a2093` measured both forms. Sizes are built / expected. Register and stack counts are the corresponding diff tags. Offsets below are relative to each function.

| Endpoint alignment | Function | Differing lines | Register / stack | Bytes | Score | First difference from target |
|---|---|---:|---:|---:|---:|---|
| 4 B | `Stg_fx_sparks_update` | 103 | 38 / 21 | 904 / 864 | 5603 | At +0x00 the frame grows from 96 to 112 bytes. The first register change at +0x4c uses s3 in place of s4. |
| 4 B | `Stg_fx_spark_line` | 0 | 0 / 0 | 248 / 248 | 0 | MATCH throughout. |
| 2 B | `Stg_fx_sparks_update` | 88 | 45 / 0 | 940 / 864 | 4041 | The 96-byte frame returns. At +0x0c the compiler forms the entry pointer in t2 ahead of the s8 save. It spills that pointer at +0x38. |
| 2 B | `Stg_fx_spark_line` | 17 | 7 / 0 | 272 / 248 | 1310 | At +0x78 the high constant goes to a1 in place of a0. |

**Caller.** Both size assertions gave 8 bytes. At alignment 4, cc1's initial RTL loads four words into the argument registers. At alignment 2 it reads eight halfwords and the allocation dump shows the shifts and combines for all four registers. From the brightness store through the call delay slot, excluding the store itself, the target and trial each have eight unsigned halfword loads, four shifts and four combines. The control has four word loads and an empty delay slot.

The extra writes occur **before** that interval. The target writes six projected coordinates. The control also builds and copies two packed arguments (four extra halfword stores and six word stores). The trial initializes both 8-byte objects with four pairs of partial word stores at +0x8c through +0xb8, then writes the same six coordinates. Matching the reload counts still costs eight extra initialization instructions. The first reload also uses v0 where the target uses v1.

**Callee.** In the control the start and end xy words load at +0x80 and +0x8c. In the trial each becomes two halfword reads and a pack. The first xy store moves from +0x88 to +0x90, the constant colour store from +0x94 to +0xa0 and the second xy store from +0xa0 to +0xb0. The relative order of these stores survives, but their timing and the word reads do not.

Either result ends experiment 5. The isolated link rejected this declaration before any trial in st14 or st1a. The 88-line caller is 76 bytes too large and the helper grows by 24 bytes. Keep the existing by-value type and initialized arguments.

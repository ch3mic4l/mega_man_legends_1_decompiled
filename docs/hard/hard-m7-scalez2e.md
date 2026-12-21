# m7-scalez2e: `STG_SET_SCALEZ_COLOUR` over the st05 +0x15C stores

Lane 6 (mml-coder6), base `569abb771`, measured on 2026-11-08 with `tools/diff.py FUNC --unit st05/UNIT` on the lane's tree. The macro
(user ruling 2026-11-07, `include/ovl/stgrec.h`, cherry-picked from swfix `b5cb406de` as 229ef0318) replaces each hand-written cast word
store at +0x15C. The colour half is 0 at every site. Each z constant was checked against the asm. P2 (scalez1-r1 review): a function that holds any
other hand-written cast or byte-offset word/halfword access over typed fields stays FUNCTIONAL even when it matches. Each promoted
body was grepped for `*(u32 *)`, `*(s16 *)` and `+ 0x` casts, and every hit was read.

## MATCHING (3)

| Function | Unit | Macro | P2 grep |
|---|---|---|---|
| `Stg_near_actor_init` | near_actors | `(actor, size_b, 0)` | One hit: the `StgSub348 *` view at +0x348 tagged `/* PS1-layout */`, the typed sub-record pointer accepted on 2026-10-26 (swfix precedent 42d9ea230). No cast store or read. |
| `func_8011A87C` | stage_objects | `(obj, 0x200, 0)` | clean |
| `func_8011F720` | stage_objects | `(obj, 0x200, 0)` | clean; the `void *` sub-record at +0x4E0 is read only as bytes (`sub[0x15]`), the same form as about 196 other MATCHING uses in 19 files |

## FUNCTIONAL with the macro (7)

| Function | Unit | Macro | Why it stays |
|---|---|---|---|
| `func_8010FE4C` | near_actors | `(obj, 0x200, 0)` | P2: word stores at +0x44/+0x48 over f44/f46 and f48/f4A, a halfword at +0x0A over state/f0B, a cast view at +0x368. One honest attempt (field pairs): 10 lines, score 920. |
| `Stg_init_actor_companion` | companion_attackers | `(obj, 0x200, 0)` | P2: `u16` at +0x0A, words at +0x08/+0x0C and +0x64, sub-record word casts at +4/+8. Too many sites for one honest attempt to reach a match. |
| `func_80116668` | leashed_route_actors | `(obj, 0x180, 0)` | P2: an unaligned `StgPos` copy over f364..f36A. The honest field stores score 1830. |
| `func_80116A2C` | leashed_route_actors | `(rec, 0x21A, 0)` | P2: the same +0x44/+0x48/+0x0A casts, u16/u32 casts in the support view at +0x348, a `StgPos32` copy from f1C. One honest attempt: 7 lines, score 905. |
| `func_8011ADB4` | stage_objects | `(obj, 0x400, 0)` | P2: a `u8 *` view at +0x440 with many word/halfword casts, plus +0x64, +0x0A and +0x186. |
| `func_8011DE74` | stage_objects | `(obj, 0x200, 0)` | P2: byte-offset casts at +0x520 (u32) and +0x524 (s32) inside `pad4F4` (refused 11-03/11-04). Typed fields there would change `include/ovl/stgrec.h`, which farmhits, lane4 and swfix change. |
| `Stg_init_animation_block` | stage_objects | `(rec, 0x200, 0)` | P2: a word at +0x64 over f64/f66, words at +0x504..+0x510. One honest attempt (field pairs): 3 lines, score 305. |

All ten functests pass with the macro (PC: two u16 stores).

## Skipped (11): file changed by another branch (farmhits)

| File | Functions |
|---|---|
| `src/ovl/st05/roamers_and_spawns.c` | `func_80107FF0`, `func_8010A860` |
| `src/ovl/st05/hoppers_and_offset_actors.c` | `func_8010B8B0`, `func_8010BBFC`, `func_8010C1F4` |
| `src/ovl/st05/vertical_scene_actors.c` | `func_8011049C`, `func_80110C64` |
| `src/ovl/st05/talk_npcs.c` | `func_80111CEC` |
| `src/ovl/st05/paprika_and_talkers.c` | `func_80117130`, `func_80117380`, `func_801179D4` |

These keep their cast store and device comment until farmhits merges. They are the next sweep.

# m7-retry25b r1: thirteen census-listed FUNCTIONAL retries (decomp lane)

Lane decomp (mml-coder2), base `9fce5239f`, no master merge, 2026-11-10. Pool: the census batches decomp-1 and decomp-2
(`functriage1`) without their (L6) rows and without st08 `func_801055A4`. No other open branch (`swfix farmhits lane3 lane4
lane6`) changes any of the files, so none was skipped for that. Figures: `tools/diff.py FUNC --nonmatching --unit stXX/UNIT`
(the whole file built with `-DNON_MATCHING`; a FUNCTIONAL neighbour of another size can move a jump target, which shows as a
differing line with the same offset from the function start).

## MATCHING (3) and already MATCHING on this branch (2)

| Function | Unit | Form |
|---|---|---|
| st06 `func_80108394` | `near_actors` | the MATCHING st05 `func_8010A860` form (F205): pair macros for the seven hand-written word clears and the three `state`/`f0B` halfword clears |
| st08 `Stg_near_actor_init` | `near_actors` | unchanged C: the st04 form of its 14 MATCHING copies; it stayed FUNCTIONAL only for the old +0x15C cast, already `STG_SET_SCALEZ_COLOUR`. The `StgSub348` view uses five real fields (10-26 / 11-10 rule) |
| st08 `func_80105C2C` | `near_actors` | master's m7-st19tail1 r2 body, copied verbatim (pair macros, `StgMove` copies, the `St08Words70` view with both words used: allowed 2026-11-10). The typedefs are master's too, so the next master merge only meets the dropped `#ifdef` lines |
| st05 `func_8011049C` | `vertical_scene_actors` | MATCHING on this branch since m7-retry22b r1 (`760c5e8c4`, in review); not touched |
| st06 `func_8010F35C` | `timed_motion_actors` | MATCHING on this branch since m7-retry22b r1 (`17b1a6bff`, in review); not touched |

## Stay FUNCTIONAL (8)

| Function | Unit | Size | Figures (honest form) | Why |
|---|---|---|---|---|
| st0a `func_801094F8` | `woods_boss` | 364 B | 11 lines, 384 vs 364 B | The original tests `Game_stage` and the sub-stage byte beside it with one `lhu` against 0xA. `Game_stage` is an `s8` (`Game_work+0x50`); the honest two byte tests give two `lb`. The MATCHING st10 copy `func_8010619C` gets the `lhu` from `extern u16 Game_stage;`, an extern that is not the object's real type, so it was not copied (question 1) |
| st0c `func_80106478` | `turning_and_leashed_actors` | 364 B | 11 lines, 384 vs 364 B | the same (`Game_stage` halfword) |
| st11 `func_80104DB4` | `npcs_and_shooters` | 364 B | 11 lines, 384 vs 364 B | the same (`Game_stage` halfword) |
| st08 `Stg_init_inward_slide` | `near_actors` | 468 B | master's st19tail1 body: MATCH | The view `StgInward348` has `u16 f2` at +0x34A over the two bytes `StgSub.f2` / `cnt` (`sub->f2 = rec->f56`), the form refused 2026-11-10 ("a `u16` view at +0x34A over two byte fields"; the computed-pair macro covers it), and `u32 f8` over `f350`/`f352`. Waits for lane6's computed-pair macro (m7-d16macros1). Unchanged here |
| st08 `Stg_init_animated_object` | `walkers_and_painter` | 320 B | this branch's body with pair macros: MATCH; master's body: matched in st19tail1 | The word clear at +0x348 covers `sub.flags` (u16) and the bytes `f2`/`cnt` (`*(u32 *)&rec->sub = 0` here, `St08AnimTail.f0` on master): the three-field case of the refused `STG_CLEAR_WORD`. Waits for lane6's three-field macro (`STG_SET_HALF_BYTE_BYTE`, used by lane6's F92 promotions). Also: +0x358..0x35A are raw byte casts here (master's `St08AnimTail` types them). Unchanged here |
| st05 `func_80110C64` | `vertical_scene_actors` | 212 B | MATCH (the FUNCTIONAL body) | F92 family. `*(u32 *)&obj->sub = 0` (u16 + two bytes) has no allowed form on this branch; lane6 promoted four copies (st0c `func_80105794`, st03 `func_8010BA38`, st0a `func_80107700`, st10 `func_801054B8`) with `STG_SET_HALF_BYTE_BYTE` in m7-retry25f r1, not merged. Copy that form once it lands. Unchanged here |
| st06 `func_8010C5C4` | `near_actors` | 212 B | 2 lines | the same F92 copy; the same wait |
| st0a `func_8010B444` | `woods_boss` | 260 B | 7 lines | as in `docs/hard/hard-m7-retry23b.md`: the word clears at +0x08/+0x0C over four byte fields need the four-field macro (lane6), and an a0/s0 register choice in the tail is left (farm permuter found nothing in families10 and retry8b). Unchanged here |

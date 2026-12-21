# Player byte access after HARDHAND5-Q1 (a)

At BASE `4d17848d3009`, no remaining FUNCTIONAL body in the hard logs qualified for an accessor-only retry.
`include/plwork.h` permits `PLW_U8(off)` for an unsigned byte at a constant offset when the typed access changes code generation.
The survey covered `docs/hard.md` and `docs/hard/*.md`, including historical names and references to bare player subscripts.

## The resolved case

In st06 `St06_step_intro`, state 6 increments the step, masks the flags and clears byte 0x76.
[fbf09a1](hard-m7-fbf09a1.md) measured a linked match with the flag update before the clear.
[hardhand5](hard-m7-hardhand5.md) records the S5 refusal and its resolution in plwacc1.
All three accesses already use the macro in `src/ovl/st06/intro_cue_steps.c`. The earlier alias experiment
in [opusform7](hard-m7-opusform7.md) concerned the same function.

## Remaining exclusions

| Function | Why the accessor cannot resolve the case |
|---|---|
| st02 `Stg_scene_step_start` (formerly `func_80101CC0`) | [swfix27](hard-m7-swfix27.md) already obtained identical bytes with typed `f00`. [fableswarm2](hard-m7-fableswarm2.md) traced the remaining three lines to the third argument of `Cd_enqueue_2`. F135-Q1 (b) keeps it FUNCTIONAL. |
| main `Actor_pools_update_distances` | [mainpromo3](hard-m7-mainpromo3.md) and [opusswarm2](hard-m7-opusswarm2.md) use a variable offset to address a record for a position copy. Already FAKEMATCH with frame padding. |
| main `Nearobj_pick_screen_centre` | The F117 record walk in [opusswarm2](hard-m7-opusswarm2.md) would need a player array alias. FM8-R R1 still excludes the asm-label alias. |
| st19 `St19_step_aim_release_child` | The F217 trial in [opusswarm2](hard-m7-opusswarm2.md) still had a saved-register swap independent of the +0x56 relocation. |
| shl_05 `Shl05_initialize_shot` | [fabletest1](hard-m7-fabletest1.md) obtained a linked match. The signed byte at +0x51E indexes eight rows and its range remains unproved. |

These are historical results. No new body was tried or promoted.

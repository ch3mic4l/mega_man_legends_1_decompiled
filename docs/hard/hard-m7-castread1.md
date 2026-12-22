# m7-castread1: census MATCH rows held only by a cast read (lane6, 2026-11-19)

Brief: `.team/m7-castread1-r1-task.md` (orchestrator). Pool: the 31 rows of lane1's m7-functriage4 census classed
`ub-blocked:cast-read` with a recorded MATCH body (`/home/chris/MML1-farmhits/.team/functriage4.tsv`). The lever: read the real typed
field, or the kind's typed view (`docs/record-kinds.md` form 2, ruling (c) of 2026-11-18 19:45), relink, and promote on linked byte
identity. Rows that need a new union, or a layout not yet established, go to census question 5 (below) instead. BASE `4b26d0656`
(master was already merged). (The brief also names `docs/hard/hard-m7-framesib4.md` for the row log; this file is that log.)

Original result (castread1 r1, before m7-castread1fix2): 6 functions FUNCTIONAL -> FAKEMATCH(D7, edited body), 4,344 B (two families
of three). After m7-castread1fix2: 3 FAKEMATCH, 2,460 B (the 820 B `StgTurnGateRec.gate` family); 3 returned to FUNCTIONAL, 1,884 B
(the 628 B `StgChildLinkRec.child` family, pending the post-promotion PC-macro ruling). 11 rows excluded `branch-changed`;
14 rows stay FUNCTIONAL with the reasons below. Measured tries: the two families (linked MATCH), `Stage_effect_pickup_test` (linked MATCH,
reverted: master's own m7-retry41mfix demoted the same typed form for bound-overrun).

## New kind types (`include/ovl/stgrec.h`)

- `StgChildLinkRec` (0x4C): st0e kind 7 of `D_80110604` (update `func_8010B810`, states `D_8011068C`; st13 `D_801177A8`, st14
  `D_80115568`). State 0 (`Stg_obj_init_child`) stores the child's address at 0x48 as one word (`STG_SET_HALF_PAIR_WORD` over f48/f4A);
  state 1 reads it back as `u32 child`.
- `StgTurnGateRec` (0x38): st0e kind 0 of `D_80110604` (`func_80109DB0` -> `D_80110624[f08]`; state 1 `func_8010A228` ->
  `D_80110630[f09]`), an 0x50-byte actor (`Pool_classE0_records` pool). State 0 (`func_80109DEC`) stores 0, the heading and 0 at 0x30/0x32/0x34,
  passes 0x30 to `RotMatrixYXZ` as an `SVECTOR`, and stores a word at 0x2C; `StgTurnGate2C gate` = `u32 ground_y` + `SVECTOR rot`.
- The region macros are swfix's verbatim (its `ee9c7102a`, `ceca3cf24`: `STG_REC_010_B`, `STG_REC_02C_GENERIC`, `STG_REC_038`,
  `STG_REC_048_GENERIC`, `STG_REC_04C`, ...): my first split at 0x48 and at 0x2C used the same names with other text, and
  `tools/branchclash.py` reported `CONFLICT include/ovl/stgrec.h with swfix`; the 820 B commits were reverted, the header re-cut from
  swfix's region hunks, and the family re-landed (branchclash OK).

## Rows

| function | bytes | disposition | figures / reason |
|---|---:|---|---|
| st0e `func_8010B9D0`, st13 `func_80107640`, st14 `func_80103B10` | 628 | **FUNCTIONAL pending the post-promotion PC-macro ruling; linked identity proven with the PS1_P_LOW body** (m7-castread1fix2: FAKEMATCH withdrawn, the castread1fix `PS1_P` -> `PS1_P_LOW` edit came after promotion; body and zero-link functest rows kept) | the word at 0x48 as `((StgChildLinkRec *)rec)->child`: `tools/diff.py` nonmatching MATCH x3, then linked MATCH x3; D7 left (the `&f2C` address used after up to five calls). Functests: st13's kept; st0e and st14 had none, so `st0e_Stg_scene_flag_wait_and_shrink` / `st14_Stg_scene_flag_wait_and_shrink` were added as copies (identical opcodes; st14 calls `__real_` because `FTG_ST14_3B10` wraps it): PASS 720,543 checks each, hand mutant (child f08 = 3) killed |
| st0e `func_8010A2A4`, st13 `func_80105F14`, st14 `func_801023E4` | 820 | **FAKEMATCH(D7, edited body)** | the heading at 0x32 as `gate->rot.vy` through `StgTurnGate2C *gate = &((StgTurnGateRec *)obj)->gate` (was a raw `u8 *` + 0x2C and an `s16` cast): nonmatching and linked MATCH x3; D7 left (one use after the flag calls); functests kept, PASS 1,570,151 / 3,015,072 / 6,239,192 checks |
| main `Stage_effect_pickup_test` | 296 | functional (bound-overrun) | measured: `u16 D_80097EEC[][4]` + a one-use table local, and the amounts as one table of 16-byte rows (`zenny[4]`, `other[4]`; splat's `Pickup_life_amounts` is `.other` of row 0): linked MATCH, committed, then reverted. Master's m7-retry41m / retry41mfix (after BASE) made the same typing and demoted it: the signed mode byte and the unbounded entry f0A index past the linked objects (user 2026-11-01 bound-overrun); a row type does not change that |
| st09 `func_8010BED8`, st0e `func_80103710`, st1d `func_8010E278` (F301) | 268 | functional (question 5) | the mode test reads f08..f0B as one word (`& 0xFFFF00 == 0x60000`, i.e. f09 0 and state 6) and the same body stores f09 and state as bytes: a word plus its byte fields in one kind is a union, not a layout; logged under question 5, not measured |
| st09 `func_8010F8E8`, st13 `func_8011043C`, st1a `func_8010FB10` | 384 | functional (question 5) | +0x354 is used as a word (`func_80031F84`'s result, the high-half test, `+= 0x800`, the high-half clear) and as its low halfword (`.w` arithmetic) in one body: a union in one kind; +0x368 a flags word over the generic f368/f36A. Not measured |
| st09 `func_80118DC0` | 512 | functional (layout not established) | f2C used as two halfwords (the low-half mask store, the `+0x2E` bit) and +0x18 passed to `ScaleMatrix` as a `MATRIX` whose `t[]` overlaps 0x2C..0x37: the kind is not established. Not measured |
| st0e `func_80109DEC`, st14 `func_80101F2C` | 1,084 | functional (narrow copy) | `StgTurnGateRec` covers its +0x2C/+0x30 casts, but the narrow copy `w2` (refused 2026-11-01, outside the FAKEMATCH classes) stays. Not measured |
| st0b `func_8010179C` | 200 | functional (no typed form) | the cast load of +0x24 is what keeps it below the two stores; `rec->f24` (already `u32`) lets the scheduler hoist it (14 lines, 196 / 200 B, recorded in the body); a kind field is the same struct access. Not measured |
| st06 `func_80105D20` | 2,296 | functional | the f38 word could take a kind field, but the unused frame locals (D5, not an allowed FAKEMATCH class) leave it FUNCTIONAL either way. Not measured |
| st06 `func_8011146C` | 1,232 | functional (layout not established) | +0x364 as a pointer word over f364/f366 and the `St06Lift328` view at +0x328: the kind needs its own region split at 0x364 (`STG_REC_364_GENERIC`). Not measured |
| st05 `Stg_init_actor_companion` | 1,152 | functional (question 5) | the +0xC word copy spans four live byte fields of two records, and cast word stores (D14/D16) remain. Not measured |
| st1b `func_80108EDC` | 332 | functional (layout not established) | a halfword read from the byte region at f4E0; the kind is not established. Not measured |
| st00 `func_8010F9F4` | 660 | excluded `branch-changed` | swfix (`d90e3f5fa`) |
| st00 `func_80114170` | 512 | excluded `branch-changed` | lane3 changes `src/ovl/st00/ruin_objects.c` |
| st05 `func_8010B438` | 388 | excluded `branch-changed` | swfix |
| st0a `func_80111680` | 264 | excluded `branch-changed` | swfix |
| st0b `func_8010B118`, `func_8011602C` | 368, 264 | excluded `branch-changed` | swfix |
| st0d `func_8010BB48` | 264 | excluded `branch-changed` | swfix |
| st13 `func_80103C20` | 268 | excluded `branch-changed` | swfix (`src/ovl/st13/stage_entry_and_ruins_foes.c`) |
| st14 `func_8010A02C` | 268 | excluded `branch-changed` | swfix |
| st1d `func_8010965C` | 268 | excluded `branch-changed` | swfix |

## Census question 5 (layouts vs unions)

Rows this task logs under the open question instead of forcing a union: the F301 mode word at +0x08 (word test plus byte stores of f09
and state in one body; st09/st0e/st1d copies here, st14/st1d copies excluded), the +0x354 word / low-half pair of the 384 B trio, and
st05 `Stg_init_actor_companion`'s +0xC word over four byte fields. Each would need a union member in a kind type (word and subfields
used together, as MojiSlot +0xB8 under ruling (d)); none is proven to be one kind's only representation yet.

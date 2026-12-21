# m7-retry34a: functriage3's B0 / B0c (byte-identical D7 bodies) and codegen batch B1

Range base `154532d4b` (farmhits). The lists are m7-functriage3's (`.team/functriage3.tsv`, rewritten by m7-functriage3fix). Each body was
unwrapped in the real file and measured in the linked build (`tools/diff.py --unit`; `make check` before each commit). The FAKEMATCH rule
for this task: the FUNCTIONAL body promoted unchanged (only the wrapper, the marker and comments), an allowed class named, the functest kept.

## Kept FUNCTIONAL (B0c)

| unit | function | file | why | candidate |
|---|---|---|---|---|
| st06 | `func_80108F6C` | `src/ovl/st06/text_80107B94.c` | the body reads the sub f2/cnt byte pair through `*(u16 *)((u8 *)s2 + 2)` (excluded class `cast-read`, `tools/fakematch.py --check`), and stores the state/f0B pair through the `StgStateHw` view | **FAKEMATCH candidate (ruling pending)**: the same body with `STG_GET_BYTE_PAIR_HALF(s2->f2, s2->cnt)` and `STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0)` (the form of its st11 twin `func_80101218`, FAKEMATCH(D7) in this range) builds byte-identical in place (measured, `make check` green, reverted). That is a changed body, so it waits for the user's FAKEMATCH body ruling |
| st14 | `func_8010EE98` | `src/ovl/st14/boss_and_lake_group.c` | `*(StgPos *)(p + 0xC) = *(StgPos *)&record->f180[idx]`: an `SVECTOR` element read through a `StgPos` view (a type pun; the 2026-11-10 refusal of a whole `StgPos` copy through a view), not one of the FAKEMATCH style classes | no: the honest form needs the post-1.0 per-kind record types |
| st05 | `func_8011DE74` | `src/ovl/st05/text_8011A194.c` | back to FUNCTIONAL (m7-retry34afix, review P2): byte-identical, but its +0x520 / +0x524 word stores are byte-offset casts into `pad502` (refused, `docs/hard/hard-m7-scalez2e.md`), not the allowed `STG_SET_SCALEZ_COLOUR` at +0x15C; the functest `st05_func_8011DE74` is restored (16,200 checks) | only with an authorized typed layout at +0x520 / +0x524 (the two-word view of `docs/hard/hard-m7-retry26a.md` was 12 lines off) |
| st14 | `func_8010ED0C` | `src/ovl/st14/boss_and_lake_group.c` | back to FUNCTIONAL (m7-retry34afix, the same recheck): halfword stores at +0x56E / +0x572 (`sub + 0x8E` / `+ 0x92`) and word reads in `pad502` through byte-offset casts (excluded classes D14 / D16 / cast-read) | the same typed layout |
| st14 | `func_8010EFF8` | `src/ovl/st14/boss_and_lake_group.c` | back to FUNCTIONAL (m7-retry34afix): word stores at +0x4E0 into the byte array `f4E0` through a cast pointer | the same typed layout |
| st14 | `func_8010F268` | `src/ovl/st14/boss_and_lake_group.c` | back to FUNCTIONAL (m7-retry34afix): word stores at +0x54C / +0x550 into `pad502` through byte-offset casts, the st05 form | the same typed layout |

Promotion totals after m7-retry34afix2: B0 4 FAKEMATCH (1,296 B: st11 `func_80101218`, st0c `func_80103990`, st10 `func_80103010`,
st19 `func_80113548`) plus st0a `func_801029CC` FAKEMATCH, listed apart: functriage3 marks it `needs-functest-D7` with no batch; it
follows the brief's 1,684 B total and became eligible once its new functest was registered. B0c: none promoted (st05 and the three
st14 bodies above are FUNCTIONAL again). B1: 2 MATCHING (248 B: `Stage_choice_increment`, `Stage_choice_set`).

## B1 misses (measured in place; tries listed per row)

| function | file | in place | tried | left |
|---|---|---|---|---|
| `func_80039E50` | `main/game_80037534.c` | 8 lines (140) | `CAMW(0x3C) = Camera_follow_distance = 0x200;` (8 / 140) and `Camera_follow_distance = CAMW(0x3C) = 0x200;` (8 / 335) | the `D_800A3964` load is scheduled above the two 0x200 stores (card-t9zy, solsw96 tried the rest) |
| `func_80012A5C` | `main/game.c` | 2 lines (10) | none: the two lines are the `.rodata` literal order (`D_80010040` against `D_80010000`) | becomes C only with `func_8001246C`'s `INCLUDE_RODATA` blob (retry32a row 113) |
| `func_8003EEC0`, `func_80110630`, `func_80117B0C`, `func_80046008` | | 1 line each (225 / 200 / 5 / 260) | measured only (6, 2, 3 and 4 rows since 2026-11-10 already, permuter runs included) | delay-slot or copy-propagation choices with no plain form found yet |
| `func_800137D4` | `main/game.c` | 8 lines (250) | measured only | blocker class refused-form:frame-sibling (regperm1) |

## B1 results

`Stage_effect_pickup_test` (was `func_80046A0C`, `main/game_80043F34.c`, 296 B) is FUNCTIONAL again after m7-retry34afix review P2.
The earlier retry went from 10 lines (610) to 4 (320) with indexed halfword loads and `reach * 2`, then reached score 0 with one row
pointer per arm (permuter job `ljcvq2bi`, 191 s). The retained C reads halfwords through casts over the declared byte arrays
`Pickup_reach`, `Pickup_amounts` and `Pickup_life_amounts`. The cast-read ruling requires the PS1 assembly and the restored
`src/pc/functest/Stage_effect_pickup_test.c` fixture. A future retry needs verified halfword declarations and fresh byte-identity evidence.

`Stage_choice_increment` / `Stage_choice_set` (were `func_8003B4BC` / `func_8003B540`, 1 and 5 lines) are MATCHING with the word read
written as `*((u32 *)row + (record >> 4))` at each use. Both address whole words in the declared `s32 Stage_choice_words[]` through its
corresponding unsigned type `u32`. The stage-to-group table `Stage_choice_group_by_stage` is read at its declared signed byte width.

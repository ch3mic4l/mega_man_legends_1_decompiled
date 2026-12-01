# m7-permhits1: farm permuter sweep hits (permsweep-1130)

Sweep of the FUNCTIONAL rows up to 1,500 B, two seeds each (ledger `permsweep-1130`, 2026-11-30). One row per hit; the
figures are `tools/diff.py` on a linked build of this branch.

| Function | Unit | Bytes | Permuter hit | Honest form tried | Outcome |
| --- | --- | --- | --- | --- | --- |
| `Moji_cmd_call_selected` | `main/game_800485E4` | 112 | Seeds 1 and 2 score 0. Both change `func_8001DA8C` from `void` to `unsigned short` return; both also compute `Moji_call_index \| 0x500` into a temp before the stack store (seed 2 also parks the constant 4 in a local). | The flag temp before the store, with the real `void` prototype (`func_8001DA8C` is MATCHING C returning nothing): 4 differing lines, 116 vs 112 B (score 170), the same residual load-delay slot that [fnlmain2](hard-m7-fnlmain2.md) recorded. | Refused: the match needs an incompatible callee return type ([P5] `incompatible-call`, [M11]); seed 2's parked constant is [P13]. Stays FUNCTIONAL; third zero-score sweep with the same device (see [fnltriage1](hard-m7-fnltriage1.md)). |
| `Stg_colour_fade_step` | `st1a/text_8011C870` | 436 | Seeds 1 and 2 score 0: seed 1 changes `Fog_set_far_color_and_near` to `volatile long`, seed 2 `Pool_defer_class60_free` to `unsigned int`; no body change. | None needed beyond the base: the current C differs in register choice only (`v0` for `t2` in the four products; 8 differing lines, score 40); any non-`void` call in the body closes it. Both callees are MATCHING C in main and return nothing. | Refused: incompatible callee return type ([P5], [M11]); the same as the P165 row of the earlier sweep. Stays FUNCTIONAL. |
| `Stg_colour_fade_step_alt` | `st1a/text_8011C870` | 436 | Seed 1: `Fog_set_far_color_and_near` to `unsigned int`; seed 2: `Pool_defer_class60_free` to `volatile char`; no body change. | The same as `Stg_colour_fade_step` (identical asm, 8 lines, score 40). | Refused: [P5] `incompatible-call`, the same as P166. Stays FUNCTIONAL. |
| `Map_wall_resolve_diagonal` | `main/game_800485E4` | 724 | Seeds 1 and 2 score 0: one `do { } while (0);` after `t = dx * dz`. | The hit as is (no other form needed); linked `tools/diff.py`: MATCH; `make check` byte-identical. | FAKEMATCH(reload-block, edited body), commit `91302479c4`; functest `Map_wall_resolve_diagonal` PASS (60,086 checks). The earlier 4-line residual: [cgen1a](hard-m7-cgen1a.md). |
| `St06_step_damage_and_death_fx` | `st06/text_80117290` | 760 | Seed 2 scores 0: state 1's four offset statements duplicated in both arms of `if (rnd \|\| rec->pos.x)`. | The hit, written with `!= 0` tests; linked `tools/diff.py`: MATCH; `make check` byte-identical. | FAKEMATCH(D12, edited body) (F2 duplicate arms, 2026-11-18 ruling), commit `bf81c182ba`; functest `st06_St06_step_damage_and_death_fx` PASS (4,992 checks). |

Note on the st1a pair: the register-only residual closes with any int-returning callee, which suggests the original st1a source called one of
the two without a prototype in scope (implicit `int`). The rules have no form for that ([M11]: shared prototypes only), so it is a question
for the user, not a form to try.

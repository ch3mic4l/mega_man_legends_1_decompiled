# m7-promo1hits1 r1: the promo1 permuter sweep's five score-0 hits

The promo1 sweep (121 FUNCTIONAL functions, PROMO-Q1 (b), user 2026-12-11) found five exact hits. One landed, four stay FUNCTIONAL.

| Function | Unit | What the hit changes | Outcome |
| --- | --- | --- | --- |
| `Map_probe_trigger_part` | main/collide_moji_hud | wraps the box loop in a one-statement `do { } while (0)` | FAKEMATCH(ps1-split, F1, edited body): F1 is an allowed class ([P3]), PS1_COPY_OVERLAP is MC-Q1's; functest kept |
| `Stg_colour_fade_step` | st1a/boss_and_shots | declares `func_800318D8` (main, `void`, MATCHING) as `volatile unsigned int` | stays FUNCTIONAL: [P5] `incompatible-call` |
| `Stg_colour_fade_step_alt` | st1a/boss_and_shots | declares `Fog_set_far_color_and_near` (main, `void`, MATCHING) as `volatile unsigned int`, plus a one-use temp for `steps - step` | stays FUNCTIONAL: [P5] `incompatible-call` |
| `St14_step_walk_and_turn` | st14/boss_and_lake_group | declares `func_8002FEA4` (main, `void`, MATCHING) as `volatile short` | stays FUNCTIONAL: [P5] `incompatible-call` |
| `Moji_cmd_call_selected` | main/collide_moji_hud | declares `func_8001DA8C` (main, `void`, MATCHING, same unit's neighbour file) as `int`, plus a reused temp for the call argument and the text word | stays FUNCTIONAL: [P5] `incompatible-call` ([M11]: one shared prototype that follows the definition) |

The four refused hits share one lever: the call of a `void` callee is compiled as a call that returns a value. In gcc 2.x a
value-returning call is a different insn (`call_value`, which sets `v0`), and that changes the register allocation and the
schedule around it. A likely source-level reason is that the original called these functions with no prototype in scope
(implicit `int`), but our C declares them `void` in one shared prototype, as their own definitions are. Declaring them
non-`void` only for these callers is a call through a type incompatible with the definition ([P5], refused; MC-Q2 and
PROMO-F138-Q1 opened one call each through a registered `ps1-split` macro). Only a ruling could admit them, e.g. a
registered `PS1_CALL_AS_VALUE`-style macro (PS1 arm the call through a value-returning type, PC arm the plain `void` call),
scoped to the named calls.

No variant without the return-type change was tried in this task: the permuter found none in its sweep.

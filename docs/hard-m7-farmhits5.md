# m7-farmhits5 (r1): the farm's HIT0 rows to honest C

(Continues `docs/hard.md`.) The feeder's `HIT0` rows that were still `INCLUDE_ASM` on master and the swarm tree, with no patch queued:
58 functions converted to MATCHING, one commit each, plus a `[sym]` naming-pass commit per unit. Four stay `INCLUDE_ASM`: the farm's hit
matches only with a scheduling device, and the honest form is a few lines off. The permuter (`tools/permute_farm.py`, 8 cores, 25 min)
was run on the honest form of two of them (`func_80107B48`, `func_801041A4`); its score-0 results are the same devices again. Not run for `func_80102DD8` and `func_80107D40` (the plain form is 3 and 9 lines off).

| function | size | result |
|---|---|---|
| `st13:St13_dispatch_player_area_trigger` | 100 B | **stays ASM**. The hit reads an unset local (`new_var`) and has an `if` with identical arms; both only steer the scheduler. The honest form is 96 B, 9 differing lines. |
| `st00:func_80107B48` | | **stays ASM**. The hit puts a `case 2` label inside the `else` of the `case 1` test. The honest `switch` is 3 lines off (the `ori`/`sh` pair against a `li` in the delay slot). The permuter reached score 0 only by wrapping a call in `do { ... } while (0)`. |
| `st11:Stg_roaming_npc_step` | | **stays ASM**. The hit writes `do { arg0->pos.y = y; } while (0)` in case 4. Plain, braced, `(s16)` and reordered forms are 2 lines off. The permuter's score 0 is an empty `do { } while (0)` after the store. |
| `st1a:func_80102DD8` | | **stays ASM**. The hit hoists a constant local `new_var = 0x80` above the calls and wraps `D_800BBA90 = 0; var_a3 = 0;` in `do { ... } while (0)`. The plain form is 3 lines off (the scheduling of `li 0x80`); four reorderings give the same 3 lines. |

Reused locals that the hits introduced and that are honest (a local that names a value used twice): `link` (`func_80104FF4`, st03),
`rx` (`func_80118814`, st00), the dropped `old` (`func_8010483C`, st17). They are in the code with a comment where `formlint` lists
them as needed.

Not taken: the rows the swarm queue already holds a patch for (`func_80101604`, `func_8010B810`, `func_80100FC4`, `func_80108BDC`).

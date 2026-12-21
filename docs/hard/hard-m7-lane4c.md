# Hard functions of m7-lane4c (lane 4, r1, 2026-10-23)

Plain `INCLUDE_ASM` functions of main tried in `tools/next.py --segment main` order; all still asm.

| Function | Unit | Result | What was tried |
|---|---|---|---|
| `Stage_choice_increment` | `actor_actions.c` | 1 line off (the order of two `addu`) | natural form, operand/term reorders, locals; permuter 129k iterations, nothing below a score of 10 |
| `func_8001F580` | `stage_sounds.c` | 6 lines off (`s1`/`s2` swapped) | variants a-f of the loop and pointer locals; the permuter reached 0 only with a `do { } while (0)` device, which the rulings forbid |
| `func_80012988` | `game.c` | not matched | register order; see the unit |
| `func_80031E60` | `model_tables.c` | 28 lines off | whole-body register allocation differs |
| `func_80057A24` | `collide_moji_hud.c` | reverted to asm (r2, lane4c review P2) | the plain typed or unprototyped `void` call of `func_8001DA8C` is 4 lines off (116 B against 112 B); only a `char`-returning cast (a scheduling device, plus a `VERSION_PC` branch outside `src/pc/`) matched, and neither is allowed |

Known hard from earlier rounds and not retried: `func_8006227C`, `func_8005D574`, `func_8001DD88`, `func_80017668`, `func_800177F8`, `func_8003354C`, `func_80045FE4`, `func_80046008`.

Forms that mattered for the matched ones (in the code comments): the argument increment inside a call (`++slot->draw`) instead of a statement before it; a `u16` local for the held buttons; one `_card_write` call per branch.

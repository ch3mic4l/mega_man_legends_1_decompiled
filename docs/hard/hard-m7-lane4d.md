# Hard functions of m7-lane4d (lane 4, r1, 2026-10-23)

Plain `INCLUDE_ASM` functions of main tried in `tools/next.py --segment main` order after lane4c's; all still asm. Thirty-seven functions were converted to MATCHING in this round
(the report lists them); these were not.

| Function | Unit | Result | What was tried |
|---|---|---|---|
| `func_80067B7C` | `game_80064060.c` | 55 lines off | natural forms; not close enough to be worth the permuter |
| `func_80068388` | `game_envelope.c` | 5 lines off | the permuter's only hits were scheduling devices, which the rulings forbid |
| `func_8005BFC0` | `game_800485E4.c` | 40 lines off | natural forms; the register assignment differs |
| `func_8005D6E8` | `game_800485E4.c` | 34 lines off | natural forms; the register assignment differs |
| `Effect_radial_init` | `game_80047318.c` | 6-7 lines off | permuter without a clean hit |
| `func_8003A264` | `game_80037534.c` | 5 lines off | permuter best score 160 (not a match) |
| `Actor_action_clear_obstruction` | `game_8003BE40.c` | not matched | the call to `Pool_take_class80_object` has no `a0` load (the register is left from the caller's code): no C form |
| `func_80031F84` | `game_80031618.c` | 6 lines off (308 B, built 308 B) | with `d = (s16)dir` used for the whole else branch (one local, no `turn`) the body matches; only the prologue is scheduled differently (the target moves `s0 = 0` (result) before the copy of `a2`/`a3`, ours puts it into the delay slot of the first branch). Permuter (two runs of 10 min on 8 cores): 0 only with a dead `if (dir) { dir = f(); } else { dir = f(); }` read of an unset local, which the rulings forbid |
| `func_800392CC` | `game_80037534.c` | 32 lines off (452 B against 464 B) | structure right (the blend, the two-case switch on the button counter, the scratchpad stores, `func_80037FB4`, the camera block through a base pointer); what is left is the address forms of D_800A3964 and D_800A395E (the target uses one `lui at` per access, ours forms the address in a register); array and struct extern forms were tried (the struct form conflicts with the later declaration in the same file) |
| `func_8002DE5C` | `game_8002D004.c` | 7 lines off (136 B against 144 B) | two backward sweeps over 0x560-byte records (4 ending at 0x800C4B00, 16 at 0x800A4708) calling `func_8002DEEC` when bit 1 of byte 0 is set; the loop and the decrement before the call match with `n--` at the top (`do { n--; if (rec[0] & 2) f(rec); rec -= 0x560; } while (n != 0)`). The target keeps `lui/ori` of the end address and a separate `addiu -0x560`; cc1 folds `END - 0x560` into the constant for every C form tried (one or two statements, typed record pointer, `--rec`). Needs two addresses in `include/memmap.h` (not added: the function is still asm) |
| `Thread_load_slot_program` | `game.c` | 1 line off (`addu at,s0,at` against `addu at,at,s0`) | body is the twin of `Thread_reload_current_program` for slot `idx` (the first image read through `D_801F811C`, every other slot access through the absolute address `THREAD_SLOTS + 0x14` / `+ 0x1C`); array index, byte-offset, operand-swapped and `u8 *` forms of the symbol all give the same operand order; permuter (8 min) best score 30 |
| `func_8006888C` | `game_envelope.c` | MATCHING (m7-farmhits10, `PC_HOOK st18_pool_slot_make`) | calls into an overlay: needed a `PC_HOOK` |
| `func_80017618` | `game_80017618.c` | not tried | the stack-switch asm |
| `func_80057A24` | `game_800485E4.c` | back to asm (lane4c review P2) | see `docs/hard/hard-m7-lane4c.md` |

Forms that mattered for the matched ones (in the code comments): a three-way `if / else if / else` with one `func_800341BC` call per branch where one call with a computed argument is 52 bytes shorter
(`Effect_scale_draw_step`); modifying the parameter in place (`arg0 += off`) after the stores that read it, with the offset in a local read first, so that the argument and the walking pointer share one register
(`Model_draw_sections_mode0` and its twins `Model_draw_sections_mode3`, `Model_draw_sections_mode2`, `Model_draw_sections_mode1`); a single `d = (s16)dir` local instead of `turn` and `d` in the else branch (`func_80031F84`, still 6 lines off);
`dx = d.vx = expr` for an `SVECTOR` temporary (`func_80030254`); a case order in a switch that the layout depends on (`func_80062B04`: case 1 before case 0).

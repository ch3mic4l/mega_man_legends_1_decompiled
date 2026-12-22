# m7-stageasm23 (decomp lane, r1): hard log

Overlays st1d, then st0b; overlay `INCLUDE_ASM` functions, smallest first. Guard skips (identical copy still assembly in another lane's overlay): st1d `func_80109F78`, `func_8010EB88`,
`func_8010A040`, `func_8010EC50`, `func_80109C28`, `func_80113788`; st0b `func_8010F3B8`, `func_801102A4`, `func_80110540`, `func_80111E90`, `func_80115780`, `func_80115BCC`,
`func_80115068`, `func_80115270`.

### func_80101DFC (`src/ovl/st1d/stage_entry_and_path_actor.c`, 268 B)
FUNCTIONAL after the stageasm7 r2 merge: the device-free 248 B body differs in 14 lines and stores the id at its point of use; `st1d_St1d_path_start_link_wait` models the assembly.

### func_80102B54 (`src/ovl/st1d/stage_entry_and_path_actor.c`, 520 B)
Five-case state machine over `rec->state`. Plain C: 508 B against 520 B, 24 differing lines (score 430). The target computes `(f52 & 7) * 10` twice (the idx byte and the position
words get separate registers) and addresses each table field as `lui at; addu at; lb/lwl %lo(sym)(at)`, which is the shape of separate alias externs (D_80114B52/55/56/59), not one
table. A 12-minute farm permuter run reached score 100 only with `if (g->f4C != (idx * 0))` on an uninitialized local: undefined behaviour, a device. The independent stageasm7 FUNCTIONAL body and assembly-derived functest came in with the master merge; vector access uses the PS1 address space for the full byte index. The revised FUNCTIONAL body is 512/520 B, 44 differing lines (score 655).

### Not attempted (device shapes seen on reading the asm)
`func_80100920`. The other previously listed functions are now done: `func_8010CF78`, `func_8010B77C` and `func_80102864` are FUNCTIONAL; `func_8010F180` is MATCHING.

### func_801071D0 (`src/ovl/st0b/scene_and_near_actors.c`, 200 B)
Record initialiser calling `Stg_rowtab_create`. The target frame is 0x30; the real callee takes three arguments in a0/a1/a2, and the stack word at caller +0x10 is not an incoming callee argument. The rejected candidate used a different signature and cannot establish an argument or UB requirement for the target. Its 196 B against 200 B (score 511) and loop-register differences remain the matching obstacle. The three-argument device-free FUNCTIONAL body is 212/200 B, 29 differing lines (score 1970), and retains the assembly fallback; `st0b_St0b_init_actor_rowtab_mode_3` models the assembly.

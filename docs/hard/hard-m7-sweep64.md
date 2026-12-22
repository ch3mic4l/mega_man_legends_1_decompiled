# m7-sweep64 (decomp lane, r1): the forged-stage re-sweep and the main stops

Six functions MATCHING (no FUNCTIONAL, no test needed; the cap of six is reached): `main:func_8001997C` (40 B, stage 10), `main:func_8001DF10` (220 B, stage 28), `st12:Stg_area_handler_run` (160 B, stage 18), `st0f:Stg_step_city_hall_entry_transition` (280 B, stage 15), `st15:Stg_entry_setup` and `st16:Stg_entry_setup` (356 B each, stages 21 and 22).

- **`func_8001997C`** is the sibling of `func_800199A4` (the stage hook table's next entry): the same register trick, the constant goes through `mode` to `value` in the flag branch; the plain forms (if/else, a pre-set default) give `a0` for `v0`.
- **`func_8001DF10`** is the spawn-list loop of which `func_8001DFEC` is one iteration, plus the clearing of bit 5 of the actor's byte 6. Three things were needed: the chained store `word = D_800ACD40[slot] = Scene_slot_actors[slot]` (the permuter's find, 780 -> 435), the record address as a `u32` sum (`addr = i * 0x14 + list[1]; rec = PS1_P(u8, addr)`; with the pointer sum `PS1_P(u8, list[1]) + i * 0x14` the product takes `v1` and the base `a0`, the original has them the other way round) and a **dead store in the loop test, `list[zero = 0]`** (the permuter's `list[word = 0]`; 35 -> 0 together with the sum). The dead store has no meaning I could find; a declared `zero = 0` used as the index gives 14 lines. `i` must be an `s16` (formlint: `s32` is 41 lines, 204 B).
- **`func_801003C8`** (the title controller's dispatch, the twin of `st0f:Stg_area_handler_run`) matched first try with the st0f form: `PS1_FN(StgArgFnR, D_80108410[entry])(&D_800989F8)` while scene flag 0x1FF is clear, then `PS1_FN(StgFn, ...D_801083D0[D_800C1B62]...[entry])` while it is set. `D_800C1B62` must be declared before the function. tablecheck then named the call types: the handlers take `StgRec *`, so the dispatch passes `(StgRec *)&D_800989F8`, and `func_801007B4` (the table's one entry, `s32 (void)`) got an unused `StgRec *` parameter (`MATCH` unchanged).
- **`func_80100E3C`** (st0f, a state-byte step: state 1 returns 1; state 0 with `D_800C1B62 >= 2` spawns two objects by scene flags and returns 1; anything else resets and sets flag 0x1FF, returns 0) took five forms: nested `if` for the state tests (the `switch` puts the exits in a different order), a `goto fail` so that the fail block sits last, `return 1` inside the flag-0x212 arm (that is what puts `li v0,1` in the delay slot and moves the flag pointer to `v1`) and the pointer to `PL_WORK.fBD` made in a local just before its use (`flags = &((PL_WORK *)D_800B51B0)->fBD; *flags |= 0x40;`, a pointer declared at the top is kept in `s1`). Its parameter is `s32 *h` (the table is called through `s32 (s32 *)`; tablecheck).
- **`st15:Stg_entry_setup`, `st16:Stg_entry_setup`** are the draw set-up of the title entry (sweep63's family, `docs/hard/hard-m7-sweep63.md`) in the form of `st1e:Stg_entry_setup` without the pointer to the x byte (those two address the x byte in the plain constant form). First try each. The same family is left in `st17:Stg_entry_setup` and `st18:Stg_entry_setup` (the asm has the same shape: the table symbols and the tail function change; st17 keeps the x byte in `a2`, so it may need a variant).

## Checks (base `6377212e`)
`make check` (251 files byte-identical, disc verified, tripwires) and `make pc-check` (221 files, 22 acknowledged sites) green before every commit; `formlint --range`: 7 functions (six + `func_801007B4`), clean (the `(s8)` cast of `func_8001997C` and the `s16` of `func_8001DF10` carry their comments); `tablecheck` by identity (the base tree in a scratch worktree against the current ELFs): 610 mismatches both with the same finding identities, table-reached C functions 7363 -> 7367 (the first run of the head showed eight new findings, the call types of the two dispatchers above; fixed in their own commit); `xdeclcheck.py` per changed file: rc 0 (the st16 `D_800C356D` line stays the combined `extern s8 D_800C356C, D_800C356D;` of the other files, moved up).

## The sweep (`ssweep.sh N`, 20,000 frames, a log of its own per run; tip `6377212e` with the changes of this round for the rows marked *after*)

| stage | old stop (sweep63) | new stop |
|---|---|---|
| 1 | none | none |
| 2 | `st02:func_80101CC0` (792 B) | same (mml-coder5's `st02/opening_flight_scene.c`: recorded) |
| 3 | `st03:func_80102224` (1,048 B) | none in 20,000 frames |
| 4 | `main:func_800198C0` | `st04:Stg_entry_setup` (484 B) |
| 5 | none | none |
| 6 | abort `VectorNormal` | same (sum of squares zero) |
| 7 | none (abort `SquareRoot0` when the walk leaves) | none |
| 8 | `main:func_8001FB54` | `st08:Stg_entry_setup` (500 B) |
| 9 | `st09:Stg_entry_setup` (604 B) | same |
| 10 | `main:func_8001997C` (40 B) | before: same; **after: none in 20,000 frames** |
| 11 | `st0b:Stg_entry_setup` (396 B) | same |
| 12 | `main:func_800199A4` | `st0c:Stg_entry_setup` (464 B) |
| 13 | `main:func_8001FCA4` | `st0d:Stg_entry_setup` (364 B) |
| 14 | `st0e:Stg_entry_setup` (408 B) | same |
| 15 | `st0f:Stg_step_city_hall_entry_transition` (280 B) | before: same; **after: none** |
| 16 | `main:func_8001FD3C` | `st10:Stg_entry_setup` (860 B) |
| 17 | `main:func_8001FD90` | none |
| 18 | `st12:Stg_area_handler_run` (160 B) | before: same; **after: abort** `pc_ps1_fn: R4: 0x20001300 is not a function entry` in `func_801003C8`: the forged card's entry 1 indexes past the one-word table `D_80108410` (the splat symbol; the next word is data). The original does the same call; not a port bug. |
| 19 | `main:Music_set_stage13_sequence` | `st13:Stg_entry_setup` (392 B) |
| 20 | `st14:func_801044F8` (756 B) | same |
| 21 | `st15:Stg_entry_setup` (356 B) | before: same; **after: none** |
| 22 | `st16:Stg_entry_setup` (356 B) | before: same; **after `st16:Stg_anim_start` (156 B)** |
| 23 | `st17:Stg_entry_setup` (360 B) | same (the st15 form, see above) |
| 24 | `st18:Stg_entry_setup` (356 B) | same (the st15 form, see above) |
| 25 | `st19:Stg_entry_setup` (436 B) | same |
| 26 | `main:func_80019AA4` | `st1a:Stg_entry_setup` (532 B) |
| 27 | `main:Music_set_stage1B_sequence` | `st1b:func_80100818` (520 B) |
| 28 | `main:func_8001DF10` (220 B) | before: same; **after `st1c:func_80102E3C` (276 B)** |
| 29 | `main:Music_set_stage1D_sequence` | `st1d:Stg_entry_setup` (360 B) |
| 30 | none (80,000 frames) | none in 20,000 |

None of the new stops is on the swarm list (`wave27/funcs-on-swarm.txt`); `st10` (stage 16) was in wave 26. **No main function is left as a stop in stages 1..30**: every first stop is an overlay function now. Next, smallest first: `st16:Stg_anim_start` (156 B), `st1c:func_80102E3C` (276 B), `st18:Stg_entry_setup` and `st17:Stg_entry_setup` (356, 360 B: the st15 recipe), `st1d:Stg_entry_setup` (360 B), `st0d:Stg_entry_setup` (364 B), `st13:Stg_entry_setup` (392 B), `st0b:Stg_entry_setup` (396 B), `st0e:Stg_entry_setup` (408 B), `st19:Stg_entry_setup` (436 B), `st0c:Stg_entry_setup`, `st04:Stg_entry_setup`, `st08:Stg_entry_setup`, `st1b:func_80100818`, `st1a:Stg_entry_setup`, `st09:Stg_entry_setup`, `st14:func_801044F8`, `st02:func_80101CC0`, `st10:Stg_entry_setup`.
